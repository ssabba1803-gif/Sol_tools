#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include "BackupFixture.h"
#include "Check.h"
#include "SampleMails.h"
#include "core/AppSettings.h"
#include "core/BackupService.h"
#include "core/MailDatabase.h"

using namespace backupfix;

namespace {

AppSettings emlSettings(const QString& eml, const QString& bk) {
  AppSettings s;
  s.sourceKind = QStringLiteral("eml");
  s.emlFolder = eml;
  s.backupDir = bk;
  return s;
}

// C-5: .eml 가져오기 실패를 세어 ok=false + "실패 N통"으로 보고하고,
// 성공분만 backed_up으로 두고 last_backup_at은 당기지 않아 다음에 재시도한다.
int runBackupFailureTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString data = tmp.path() + "/data";
  const QString eml = tmp.path() + "/eml";
  const QString bk = tmp.path() + "/backup";
  QDir().mkpath(data + "/attachments");
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const qint64 t0 = now - 60000;
  writeFile(eml + "/good.eml", sample::emlWaiting(t0), t0);
  writeFile(eml + "/attach.eml", sample::emlImportant(t0 - 1000), t0);
  // 첨부 저장 폴더 자리에 파일을 놓아 첨부 저장 실패를 만든다.
  const QString ym = QDateTime::fromMSecsSinceEpoch(t0 - 1000)
                         .toString(QStringLiteral("yyyy/MM"));
  const QString block = data + "/attachments/" + ym;
  QDir().mkpath(QFileInfo(block).absolutePath());
  writeFile(block, "blocker", t0);
  MailDatabase db;
  QString err;
  CHECK(db.open(data + "/sol-mail.db", &err));
  BackupService svc(db, emlSettings(eml, bk), data);
  const BackupReport r1 = svc.runBackupNow(now);
  std::cout << r1.summary().toStdString() << "\n";
  CHECK(!r1.ok);
  CHECK(r1.failed == 1 && r1.imported == 1);
  CHECK(r1.summary().contains(QStringLiteral("실패 1통")));
  CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == 0);
  CHECK(QFile::remove(block));
  const BackupReport r2 = svc.runBackupNow(now + 5000);
  CHECK(r2.ok && r2.failed == 0);
  // 이미 가져온 good.eml은 sourceKey 필터로 다시 읽지 않고, 실패했던
  // attach.eml만 새로 가져온다.
  CHECK(r2.imported == 1 && r2.duplicates == 0);
  CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == now + 5000);
  CHECK(countFiles(bk + "/mail", ".eml") == 2);
  CHECK(countFiles(bk + "/db") == 1);
  return 0;
}

// C-5: 취소 콜백이 true를 돌려주면 그 자리에서 멈추고 상태를 자세히 보고한다.
int runBackupCancelTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString data = tmp.path() + "/data";
  const QString eml = tmp.path() + "/eml";
  const QString bk = tmp.path() + "/backup";
  QDir().mkpath(data);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const qint64 t0 = now - 60000;
  writeFile(eml + "/a.eml", sample::emlWaiting(t0), t0);
  writeFile(eml + "/b.eml", sample::emlNotice(t0 + 1), t0 + 1);
  writeFile(eml + "/Sent/c.eml", sample::emlSent(t0 + 2), t0 + 2);
  writeFile(eml + "/d.eml", sample::emlFollowUp(t0 + 3), t0 + 3);
  MailDatabase db;
  QString err;
  CHECK(db.open(data + "/sol-mail.db", &err));
  BackupService svc(db, emlSettings(eml, bk), data);
  svc.setCanceled([]() { return true; });
  const BackupReport r0 = svc.runBackupNow(now);
  CHECK(!r0.ok && r0.canceled && r0.imported == 0 && r0.failed == 0);
  int calls = 0;
  svc.setCanceled([&calls]() { return ++calls > 1; });
  const BackupReport r1 = svc.runBackupNow(now);
  std::cout << r1.summary().toStdString() << "\n";
  CHECK(!r1.ok && r1.canceled);
  CHECK(r1.imported == 1 && r1.failed == 0);
  CHECK(r1.summary().contains(QStringLiteral("canceled")));
  CHECK(r1.summary().contains(QStringLiteral("실패 0통")));
  CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == 0);
  CHECK(!QFile::exists(bk + "/db/sol-mail-snapshot.sqlite"));
  svc.setCanceled(nullptr);
  const BackupReport r2 = svc.runBackupNow(now + 5000);
  CHECK(r2.ok && !r2.canceled && r2.failed == 0);
  CHECK(r2.imported == 3 && r2.duplicates == 0);
  CHECK(r2.exportedMails == 4);
  CHECK(countFiles(bk + "/mail", ".eml") == 4);
  CHECK(countFiles(bk + "/db") == 1);
  return 0;
}

}  // namespace

int runBackupCancelFailTests() {
  runBackupCancelTest();
  runBackupFailureTest();
  return g_failures;
}
