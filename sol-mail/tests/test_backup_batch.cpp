#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "BackupFixture.h"
#include "Check.h"
#include "core/AppSettings.h"
#include "core/AttachmentStore.h"
#include "core/BackupService.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"

using namespace backupfix;

namespace {

AppSettings emlSettings(const QString& eml, const QString& bk) {
  AppSettings s;
  s.sourceKind = QStringLiteral("eml");
  s.emlFolder = eml;
  s.backupDir = bk;
  return s;
}

RawMail batchMail(const QString& key, const QString& subject, qint64 sentAt,
                  const QByteArray& attData = QByteArray()) {
  RawMail m;
  m.sourceKey = key;
  m.subject = subject;
  m.fromName = QStringLiteral("발신자");
  m.fromAddr = QStringLiteral("bot@corp.com");
  m.to = QStringList{QStringLiteral("me@corp.com")};
  m.sentAt = sentAt;
  m.folder = QStringLiteral("INBOX");
  m.bodyText = QStringLiteral("본문 ");
  m.sizeBytes = 1024;
  if (!attData.isEmpty()) {
    RawAttachment a;
    a.name = QStringLiteral("poison.bin");
    a.mime = QStringLiteral("application/octet-stream");
    a.data = attData;
    m.attachments.append(a);
  }
  return m;
}

}  // namespace

// Bird MEDIUM: 2,000건 배치 한도로 잘린 미백업 메일을 한 실행에서 끝까지
// 반복 내보내고, 실패한 앞 배치 메일이 뒤 배치를 막지 않는지 검증한다.
int runExportBatchTests() {
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const qint64 t0 = now - 60000;
  // 1) 한도 2로 주입한 5통: 한 실행에서 모두 내보내고 체크포인트 전진.
  {
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QString data = tmp.path() + "/data";
    const QString eml = tmp.path() + "/eml";
    const QString bk = tmp.path() + "/backup";
    QDir().mkpath(data + "/attachments");
    QDir().mkpath(eml);
    MailDatabase db;
    QString err;
    CHECK(db.open(data + "/sol-mail.db", &err));
    AttachmentStore store(data + "/attachments");
    MailImporter imp(db, store);
    for (int i = 0; i < 5; ++i) {
      CHECK(imp.importMail(batchMail(QStringLiteral("b%1").arg(i),
                                     QStringLiteral("배치 메일"),
                                     t0 + i * 1000),
                           now)
                .mailId > 0);
    }
    BackupService svc(db, emlSettings(eml, bk), data);
    svc.setExportBatchLimit(2);
    QStringList msgs;
    svc.setProgress([&msgs](const QString& m) { msgs.append(m); });
    const BackupReport r1 = svc.runBackupNow(now);
    std::cout << r1.summary().toStdString() << "\n";
    CHECK(r1.ok && r1.failed == 0 && r1.exportedMails == 5);
    CHECK(db.pendingBackupMails().isEmpty());
    CHECK(countFiles(bk + "/mail", ".eml") == 5);
    CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == now);
    CHECK(msgs.contains(QStringLiteral("내보내는 중… 5 / 5통")));
    CHECK(QFile::exists(bk + "/db/sol-mail-snapshot.sqlite"));
  }
  // 2) 앞 배치(가장 오래된 메일)의 내보내기 실패가 뒤 배치를 막지 않는다.
  {
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QString data = tmp.path() + "/data";
    const QString eml = tmp.path() + "/eml";
    const QString bk = tmp.path() + "/backup";
    QDir().mkpath(data + "/attachments");
    QDir().mkpath(eml);
    MailDatabase db;
    QString err;
    CHECK(db.open(data + "/sol-mail.db", &err));
    AttachmentStore store(data + "/attachments");
    MailImporter imp(db, store);
    const QByteArray payload("poison attachment payload");
    const qint64 poisonId =
        imp.importMail(batchMail("p0", "독성 메일", t0, payload), now).mailId;
    CHECK(poisonId > 0);
    for (int i = 1; i < 5; ++i) {
      CHECK(imp.importMail(batchMail(QStringLiteral("b%1").arg(i),
                                     QStringLiteral("배치 메일"),
                                     t0 + i * 1000),
                           now)
                .mailId > 0);
    }
    const MailDetail pd = db.getMail(poisonId);
    CHECK(!pd.attachments.isEmpty());
    const QString victim = store.absolutePath(pd.attachments.first().relPath);
    QFile vf(victim);
    CHECK(vf.open(QIODevice::ReadOnly));
    const QByteArray keep = vf.readAll();
    vf.close();
    CHECK(QFile::remove(victim));
    BackupService svc(db, emlSettings(eml, bk), data);
    svc.setExportBatchLimit(2);
    const BackupReport r1 = svc.runBackupNow(now);
    std::cout << r1.summary().toStdString() << "\n";
    CHECK(!r1.ok && r1.failed == 1 && r1.exportedMails == 4);
    CHECK(db.pendingBackupMails().size() == 1);
    CHECK(db.pendingBackupMails().first().id == poisonId);
    CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == 0);
    CHECK(countFiles(bk + "/mail", ".eml") == 4);
    QFile rf(victim);
    CHECK(rf.open(QIODevice::WriteOnly));
    CHECK(rf.write(keep) == keep.size());
    rf.close();
    const BackupReport r2 = svc.runBackupNow(now + 5000);
    CHECK(r2.ok && r2.failed == 0 && r2.exportedMails == 1);
    CHECK(db.pendingBackupMails().isEmpty());
    CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == now + 5000);
    CHECK(countFiles(bk + "/mail", ".eml") == 5);
  }
  return g_failures;
}
