#pragma once

#include <QDateTime>
#include <QDir>
#include <QFile>

#include "BackupFixture.h"
#include "Check.h"
#include "core/AppSettings.h"
#include "core/AttachmentStore.h"
#include "core/BackupService.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"
#include "core/Sha256.h"

namespace verifyfix {

inline AppSettings emlOnly(const QString& eml, const QString& bk) {
  AppSettings s;
  s.sourceKind = QStringLiteral("eml");
  s.emlFolder = eml;
  s.backupDir = bk;
  return s;
}

struct CompressedCase {
  QString data;
  QString eml;
  QString bk;
  QByteArray payload;
  QString sha;
  QString attPath;
  QByteArray validBytes;
};

// Imports one mail with one attachment; optionally compresses the blob so the
// export must decompress it. Caches the stored file bytes for corruption
// injection and restore.
inline void setupCase(CompressedCase* c, const QString& root, bool compress) {
  c->data = root + "/data";
  c->eml = root + "/eml";
  c->bk = root + "/backup";
  QDir().mkpath(c->data + "/attachments");
  QDir().mkpath(c->eml);
  c->payload =
      QByteArray("compressed attachment payload line\n").repeated(200);
  MailDatabase db;
  QString err;
  CHECK(db.open(c->data + "/sol-mail.db", &err));
  AttachmentStore store(c->data + "/attachments");
  MailImporter imp(db, store);
  RawMail m;
  m.sourceKey = QStringLiteral("verify-1");
  m.subject = QStringLiteral("압축 첨부 검증");
  m.fromName = QStringLiteral("김과장");
  m.fromAddr = QStringLiteral("kim@corp.com");
  m.to = QStringList{QStringLiteral("me@corp.com")};
  m.sentAt = QDateTime::currentMSecsSinceEpoch() - 5000;
  m.folder = QStringLiteral("INBOX");
  m.bodyText = QStringLiteral("첨부 확인");
  m.sizeBytes = 512;
  RawAttachment a;
  a.name = QStringLiteral("data.txt");
  a.mime = QStringLiteral("text/plain");
  a.data = c->payload;
  m.attachments.append(a);
  CHECK(imp.importMail(m, QDateTime::currentMSecsSinceEpoch()).mailId > 0);
  c->sha = sha256util::sha256Hex(c->payload);
  const BlobRow before = db.blob(c->sha);
  if (compress) {
    QString newRel;
    qint64 newSize = 0;
    CHECK(store.compress(before.relPath, &newRel, &newSize));
    CHECK(db.updateBlobCompressed(c->sha, newRel, newSize));
    c->attPath = store.absolutePath(newRel);
  } else {
    c->attPath = store.absolutePath(before.relPath);
  }
  QFile f(c->attPath);
  CHECK(f.open(QIODevice::ReadOnly));
  c->validBytes = f.readAll();
  f.close();
  db.close();
}

inline void writeBytes(const QString& path, const QByteArray& bytes) {
  QFile f(path);
  CHECK(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
  CHECK(f.write(bytes) == bytes.size());
  f.close();
}

inline BackupReport runBackup(const CompressedCase& c, qint64 now) {
  MailDatabase db;
  QString err;
  CHECK(db.open(c.data + "/sol-mail.db", &err));
  BackupService svc(db, emlOnly(c.eml, c.bk), c.data);
  return svc.runBackupNow(now);
}

}  // namespace verifyfix
