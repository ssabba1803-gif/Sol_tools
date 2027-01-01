#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "BackupFixture.h"
#include "Check.h"
#include "SampleMails.h"
#include "core/AppSettings.h"
#include "core/AttachmentStore.h"
#include "core/BackupService.h"
#include "core/EmlParser.h"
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

// Min #1: 스냅샷 기록 실패 시 backed_up/last_backup_at 체크포인트가 전진하지
// 않아 ok=false로 보고하고, 다음 백업에서 같은 메일을 다시 내보낸다.
int runSnapshotFailureCheckpointTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString data = tmp.path() + "/data";
  const QString eml = tmp.path() + "/eml";
  const QString bk = tmp.path() + "/backup";
  QDir().mkpath(data + "/attachments");
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const qint64 t0 = now - 60000;
  writeFile(eml + "/a.eml", sample::emlWaiting(t0), t0);
  writeFile(eml + "/b.eml", sample::emlNotice(t0 + 1000), t0 + 1000);
  // backup/db 자리에 파일을 놓아 스냅샷 DB 폴더 생성을 실패시킨다.
  writeFile(bk + "/db", "blocker", t0);
  MailDatabase db;
  QString err;
  CHECK(db.open(data + "/sol-mail.db", &err));
  BackupService svc(db, emlSettings(eml, bk), data);
  const BackupReport r1 = svc.runBackupNow(now);
  std::cout << r1.summary().toStdString() << "\n";
  CHECK(!r1.ok);
  CHECK(r1.failed == 0 && r1.imported == 2 && r1.exportedMails == 2);
  CHECK(r1.snapshotPath.isEmpty());
  CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == 0);
  CHECK(db.pendingBackupMails().size() == 2);
  CHECK(countFiles(bk + "/mail", ".eml") == 2);
  CHECK(QFile::remove(bk + "/db"));
  const BackupReport r2 = svc.runBackupNow(now + 5000);
  std::cout << r2.summary().toStdString() << "\n";
  CHECK(r2.ok && r2.failed == 0);
  // 이미 가져온 두 파일은 sourceKey 필터로 재수집되지 않지만, 내보내기
  // 체크포인트가 전진하지 않았으므로 pending 2통을 다시 내보낸다.
  CHECK(r2.imported == 0 && r2.duplicates == 0 && r2.exportedMails == 2);
  CHECK(db.pendingBackupMails().isEmpty());
  CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == now + 5000);
  CHECK(QFile::exists(bk + "/db/sol-mail-snapshot.sqlite"));
  CHECK(countFiles(bk + "/mail", ".eml") == 2);
  return 0;
}

// 솔솔스 ②: 앞쪽 poison 메일 1통의 내보내기 실패가 뒤 메일을 막지 않고,
// 실제로 성공한 메일만 backed_up=1이 되며 last_backup_at은 전진하지 않는다.
int runPoisonExportTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString data = tmp.path() + "/data";
  const QString eml = tmp.path() + "/eml";
  const QString bk = tmp.path() + "/backup";
  QDir().mkpath(data + "/attachments");
  QDir().mkpath(eml);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const qint64 t0 = now - 60000;
  MailDatabase db;
  QString err;
  CHECK(db.open(data + "/sol-mail.db", &err));
  AttachmentStore store(data + "/attachments");
  MailImporter imp(db, store);
  const auto add = [&](const QByteArray& bytes, const QString& name) {
    return imp.importMail(eml::Parser::parse(bytes, name), now).mailId;
  };
  const qint64 poisonId = add(sample::emlImportant(t0), "p.eml");
  const qint64 good1 = add(sample::emlWaiting(t0 + 1000), "g1.eml");
  const qint64 good2 = add(sample::emlNotice(t0 + 2000), "g2.eml");
  const qint64 good3 = add(sample::emlFollowUp(t0 + 3000), "g3.eml");
  CHECK(poisonId > 0 && good1 > 0 && good2 > 0 && good3 > 0);
  // poison 메일에만 쓰이는 첨부 캐시 파일 하나를 없애 실패를 주입한다.
  const MailDetail pd = db.getMail(poisonId);
  CHECK(!pd.attachments.isEmpty());
  const QString victim = store.absolutePath(pd.attachments.first().relPath);
  QFile vf(victim);
  CHECK(vf.open(QIODevice::ReadOnly));
  const QByteArray keep = vf.readAll();
  vf.close();
  CHECK(QFile::remove(victim));
  BackupService svc(db, emlSettings(eml, bk), data);
  const BackupReport r1 = svc.runBackupNow(now);
  std::cout << r1.summary().toStdString() << "\n";
  CHECK(!r1.ok && r1.failed == 1 && r1.exportedMails == 3);
  CHECK(r1.summary().contains(QStringLiteral("실패 1통")));
  CHECK(countFiles(bk + "/mail", ".eml") == 3);
  CHECK(db.pendingBackupMails().size() == 1);
  CHECK(db.pendingBackupMails().first().id == poisonId);
  CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == 0);
  CHECK(r1.snapshotPath.endsWith(QStringLiteral("sol-mail-snapshot.sqlite")));
  // 첨부 캐시를 복구하면 다음 백업에서 poison 1통만 재시도해 성공한다.
  QFile rf(victim);
  CHECK(rf.open(QIODevice::WriteOnly));
  CHECK(rf.write(keep) == keep.size());
  rf.close();
  const BackupReport r2 = svc.runBackupNow(now + 5000);
  std::cout << r2.summary().toStdString() << "\n";
  CHECK(r2.ok && r2.failed == 0 && r2.exportedMails == 1);
  CHECK(db.pendingBackupMails().isEmpty());
  CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == now + 5000);
  CHECK(countFiles(bk + "/mail", ".eml") == 4);
  CHECK(QFile::exists(bk + "/db/sol-mail-snapshot.sqlite"));
  return 0;
}

}  // namespace

int runBackupCheckpointTests() {
  runSnapshotFailureCheckpointTest();
  runPoisonExportTest();
  return g_failures;
}
