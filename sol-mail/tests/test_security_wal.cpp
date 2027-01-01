#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>

#include <sqlite3.h>

#include "Check.h"
#include "core/MailDatabase.h"

namespace {

bool dirHas(const QString& dir, const QByteArray& marker) {
  QDirIterator it(dir, QDir::Files | QDir::Hidden);
  while (it.hasNext()) {
    QFile f(it.next());
    if (!f.open(QIODevice::ReadOnly)) {
      continue;
    }
    if (f.readAll().contains(marker)) {
      return true;
    }
  }
  return false;
}

}  // namespace

// Min MEDIUM: after a permanent delete the -wal file must not keep deleted
// bodies. secure_delete zeroes the pages and deleteMails itself runs a WAL
// TRUNCATE checkpoint (no manual PRAGMA from the caller).
int runSecurityWalChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));
  RawMail m;
  m.sourceKey = QStringLiteral("wal-k1");
  m.subject = QStringLiteral("WALSUBJ_91a2");
  m.fromAddr = QStringLiteral("a@b.c");
  m.sentAt = 1000;
  m.folder = QStringLiteral("INBOX");
  m.bodyText = QStringLiteral("WALBODY_55c1d0e7");
  m.sizeBytes = 4096;
  const qint64 id = db.insertMail(m, 0, 1000);
  CHECK(id > 0);
  // The autocommit put the row into -wal: the marker is in the folder now.
  CHECK(dirHas(tmp.path(), "WALBODY_55c1d0e7"));
  CHECK(db.deleteMails({id}));
  CHECK(!dirHas(tmp.path(), "WALBODY_55c1d0e7"));
  CHECK(!dirHas(tmp.path(), "WALSUBJ_91a2"));
  CHECK(db.countMails() == 0);
  return g_failures;
}

// Min LOW/MEDIUM: a TRUNCATE checkpoint that hits SQLITE_BUSY (another
// connection still holds a read snapshot) is not ignored silently: PASSIVE
// is tried as a fallback, lastError() records it, and a later retry succeeds.
int runSecurityWalBusyChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString path = tmp.path() + "/mail.db";
  MailDatabase db;
  QString err;
  CHECK(db.open(path, &err));
  RawMail m;
  m.sourceKey = QStringLiteral("wal-busy-1");
  m.subject = QStringLiteral("WALBUSYSUBJ");
  m.fromAddr = QStringLiteral("a@b.c");
  m.sentAt = 1000;
  m.folder = QStringLiteral("INBOX");
  m.bodyText = QStringLiteral("WALBUSYBODY_7d1c");
  m.sizeBytes = 4096;
  const qint64 id = db.insertMail(m, 0, 1000);
  CHECK(id > 0);
  sqlite3* reader = nullptr;
  CHECK(sqlite3_open_v2(path.toUtf8().constData(), &reader,
                        SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK);
  char* readErr = nullptr;
  CHECK(sqlite3_exec(reader, "BEGIN; SELECT count(*) FROM mails;", nullptr,
                     nullptr, &readErr) == SQLITE_OK);
  CHECK(db.exec(QStringLiteral("PRAGMA busy_timeout=0;")));
  QString warn;
  CHECK(db.deleteMails({id}, &warn));
  CHECK(!warn.isEmpty());
  CHECK(warn.contains(QStringLiteral("PASSIVE")));
  CHECK(!db.compactAfterDelete());
  CHECK(db.lastError().contains(QStringLiteral("PASSIVE")));
  CHECK(db.countMails() == 0);

  // Releasing the reader lets a later TRUNCATE finish and empty the -wal.
  CHECK(sqlite3_exec(reader, "COMMIT;", nullptr, nullptr, &readErr) ==
        SQLITE_OK);
  sqlite3_close(reader);
  CHECK(db.compactAfterDelete());
  CHECK(!dirHas(tmp.path(), "WALBUSYBODY_7d1c"));
  return g_failures;
}
