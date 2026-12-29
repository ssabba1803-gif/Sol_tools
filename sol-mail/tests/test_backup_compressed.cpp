#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>

#include "BackupFixture.h"
#include "Check.h"
#include "core/AppSettings.h"
#include "core/AttachmentStore.h"
#include "core/BackupService.h"
#include "core/EmlParser.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"
#include "core/Sha256.h"

using namespace backupfix;

int runCompressedBackupTests() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString data = tmp.path() + "/data";
  const QString emlEmpty = tmp.path() + "/eml";
  const QString backupDir = tmp.path() + "/backup";
  QDir().mkpath(data + "/attachments");
  QDir().mkpath(emlEmpty);
  MailDatabase db;
  QString err;
  CHECK(db.open(data + "/sol-mail.db", &err));
  AttachmentStore store(data + "/attachments");
  MailImporter imp(db, store);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  QByteArray payload;
  for (int i = 0; i < 8000; ++i) {
    payload.append("line-").append(QByteArray::number(i % 10)).append('\n');
  }
  RawMail m;
  m.sourceKey = QStringLiteral("comp-1");
  m.subject = QStringLiteral("압축 첨부 백업");
  m.fromName = QStringLiteral("김과장");
  m.fromAddr = QStringLiteral("kim@corp.com");
  m.to = QStringList{QStringLiteral("me@corp.com")};
  m.sentAt = now - 1000;
  m.folder = QStringLiteral("INBOX");
  m.bodyText = QStringLiteral("첨부 확인");
  m.sizeBytes = 512;
  RawAttachment att;
  att.name = QStringLiteral("log.txt");
  att.mime = QStringLiteral("text/plain");
  att.data = payload;
  m.attachments.append(att);
  const qint64 id = imp.importMail(m, now).mailId;
  CHECK(id > 0);
  const QString sha = sha256util::sha256Hex(payload);
  const BlobRow before = db.blob(sha);
  CHECK(!before.compressed);
  QString newRel;
  qint64 newSize = 0;
  CHECK(store.compress(before.relPath, &newRel, &newSize));
  CHECK(newSize < payload.size());
  CHECK(db.updateBlobCompressed(sha, newRel, newSize));
  CHECK(db.getMail(id).attachments.first().compressed);
  AppSettings s;
  s.sourceKind = QStringLiteral("eml");
  s.emlFolder = emlEmpty;
  s.backupDir = backupDir;
  BackupService svc(db, s, data);
  const BackupReport rep = svc.runBackupNow(now);
  CHECK(rep.ok);
  CHECK(rep.exportedMails == 1 && rep.exportedAttachments == 1);
  bool restored = false;
  QDirIterator it(backupDir + "/attachments", QDir::Files,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) {
    const QString p = it.next();
    CHECK(!p.endsWith(QStringLiteral(".gz")));
    QFile f(p);
    CHECK(f.open(QIODevice::ReadOnly));
    restored = restored || (f.readAll() == payload);
  }
  CHECK(restored);
  QDirIterator mi(backupDir + "/mail", QStringList{QStringLiteral("*.eml")},
                  QDir::Files, QDirIterator::Subdirectories);
  CHECK(mi.hasNext());
  QFile ef(mi.next());
  CHECK(ef.open(QIODevice::ReadOnly));
  const RawMail parsed = eml::Parser::parse(ef.readAll(), "backup");
  CHECK(parsed.attachments.size() == 1);
  if (parsed.attachments.size() == 1) {
    const RawAttachment got = parsed.attachments.first();
    CHECK(got.name == QStringLiteral("log.txt"));
    CHECK(got.mime == QStringLiteral("text/plain"));
    CHECK(got.data == payload);
  }
  CHECK(!QFile::exists(backupDir +
                       "/db/sol-mail-snapshot.sqlite.bak"));
  return g_failures;
}
