#include <sqlite3.h>

#include <QDir>
#include <QTemporaryDir>

#include "Check.h"
#include "StoreFixture.h"
#include "core/MailDatabase.h"

using namespace storefix;

namespace {

// Pre-v1.5 database: mails table exists without the flagged column.
bool createOldDb(const QString& path) {
  sqlite3* db = nullptr;
  if (sqlite3_open(path.toUtf8().constData(), &db) != SQLITE_OK) {
    return false;
  }
  const char* sql =
      "CREATE TABLE meta(key TEXT PRIMARY KEY, value TEXT NOT NULL);"
      "CREATE TABLE mails(id INTEGER PRIMARY KEY AUTOINCREMENT,"
      " source_key TEXT NOT NULL UNIQUE, message_id TEXT NOT NULL DEFAULT '',"
      " subject TEXT NOT NULL DEFAULT '', from_name TEXT NOT NULL DEFAULT '',"
      " from_addr TEXT NOT NULL DEFAULT '', to_addrs TEXT NOT NULL DEFAULT '',"
      " cc_addrs TEXT NOT NULL DEFAULT '', sent_at INTEGER NOT NULL DEFAULT 0,"
      " body_html TEXT NOT NULL DEFAULT '', body_text TEXT NOT NULL DEFAULT '',"
      " size_bytes INTEGER NOT NULL DEFAULT 0,"
      " has_attach INTEGER NOT NULL DEFAULT 0,"
      " folder TEXT NOT NULL DEFAULT 'INBOX',"
      " entry_id TEXT NOT NULL DEFAULT '',"
      " priority INTEGER NOT NULL DEFAULT -1,"
      " ai_summary TEXT NOT NULL DEFAULT '',"
      " project_tag TEXT NOT NULL DEFAULT '',"
      " ai_state INTEGER NOT NULL DEFAULT 0,"
      " pinned INTEGER NOT NULL DEFAULT 0,"
      " backed_up INTEGER NOT NULL DEFAULT 0,"
      " read_at INTEGER NOT NULL DEFAULT 0,"
      " imported_at INTEGER NOT NULL DEFAULT 0);";
  const int rc = sqlite3_exec(db, sql, nullptr, nullptr, nullptr);
  sqlite3_close(db);
  return rc == SQLITE_OK;
}

RawMail sample(const QString& key, const QString& subject, qint64 sentAt) {
  RawMail m = mail(key, subject, QStringLiteral("김과장"),
                   QStringLiteral("kim@corp.com"),
                   QStringLiteral("me@corp.com"), sentAt,
                   QStringLiteral("INBOX"), QStringLiteral("본문 텍스트"));
  m.bodyHtml = QStringLiteral("<p>HTML본문</p>");
  return m;
}

}  // namespace

int runFlagDbChecks() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString oldPath = tmp.path() + QStringLiteral("/old.db");
  CHECK(createOldDb(oldPath));
  MailDatabase db;
  QString err;
  CHECK(db.open(oldPath, &err));
  const qint64 now = 1800000000000LL;
  const RawMail m1 =
      sample(QStringLiteral("f1"), QStringLiteral("타이밍 확인"), now - 1000);
  const RawMail m2 =
      sample(QStringLiteral("f2"), QStringLiteral("회의 자료"), now - 2000);
  const qint64 id1 = db.insertMail(m1, 0, now);
  const qint64 id2 = db.insertMail(m2, 0, now);
  CHECK(id1 > 0 && id2 > id1);
  db.setFts(id1, m1, {});
  db.setFts(id2, m2, {});
  // Migration kept rows and defaults flagged to 0; body columns still map.
  const MailDetail d1 = db.getMail(id1);
  CHECK(d1.row.id == id1 && !d1.row.flagged && !d1.row.isRead);
  CHECK(d1.bodyHtml == QStringLiteral("<p>HTML본문</p>"));
  CHECK(d1.bodyText == QStringLiteral("본문 텍스트"));
  CHECK(db.countFlagged() == 0);

  // Single toggle.
  CHECK(db.setFlagged(id1, true));
  CHECK(db.getMail(id1).row.flagged);
  CHECK(db.countFlagged() == 1);
  MailQuery fq;
  fq.flaggedOnly = true;
  const QVector<MailRow> flagged = db.listMails(fq);
  CHECK(flagged.size() == 1 && flagged.first().id == id1);

  // Unread filter + combined filters.
  db.markRead(id1, now);
  CHECK(db.countUnread() == 1);
  MailQuery uq;
  uq.unreadOnly = true;
  const QVector<MailRow> unread = db.listMails(uq);
  CHECK(unread.size() == 1 && unread.first().id == id2);
  MailQuery both;
  both.flaggedOnly = true;
  both.unreadOnly = true;
  CHECK(db.listMails(both).isEmpty());
  CHECK(db.getMail(id1).row.isRead);

  // Bulk toggle returns the number of rows that actually flipped.
  CHECK(db.setFlaggedState({id1, id2}, true) == 1);
  CHECK(db.countFlagged() == 2);
  CHECK(db.setFlaggedState({id1, id2}, false) == 2);
  CHECK(db.setFlaggedState({id1, id2}, false) == 0);
  CHECK(db.countFlagged() == 0);
  CHECK(db.setFlagged(id1, false));
  CHECK(!db.getMail(id1).row.flagged);
  db.close();

  // Fresh v1.5 database already has the flagged column.
  MailDatabase fresh;
  CHECK(fresh.open(tmp.path() + QStringLiteral("/new.db"), &err));
  const qint64 id3 = fresh.insertMail(m1, 0, now);
  CHECK(id3 > 0 && !fresh.getMail(id3).row.flagged);
  CHECK(fresh.setFlaggedState({id3}, true) == 1);
  CHECK(fresh.countFlagged() == 1);
  fresh.close();
  return 0;
}
