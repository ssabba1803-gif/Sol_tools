#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "BackupFixture.h"
#include "Check.h"
#include "SampleMails.h"
#include "core/AppSettings.h"
#include "core/BackupService.h"
#include "core/MailDatabase.h"

using namespace backupfix;

int runBackupCliTests();
int runCompressedBackupTests();
int runBackupResilienceTests();
int runBackupCancelFailTests();
int runBackupCheckpointTests();
int runExportVerifyTests();
int runExportShortReadTests();
int runExportBatchTests();

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString data = tmp.path() + "/data";
  QDir().mkpath(data);
  const QString emlDir = tmp.path() + "/eml";
  const QString backupDir = tmp.path() + "/backup";
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const qint64 t0 = now - 60000;
  writeFile(emlDir + "/important.eml", sample::emlImportant(t0 - 3000), t0);
  writeFile(emlDir + "/waiting.eml", sample::emlWaiting(t0 - 2000), t0);
  writeFile(emlDir + "/notice.eml", sample::emlNotice(t0 - 1000), t0);
  writeFile(emlDir + "/Sent/sent.eml", sample::emlSent(t0 - 500), t0);
  AppSettings s;
  s.sourceKind = QStringLiteral("eml");
  s.emlFolder = emlDir;
  s.backupDir = backupDir;
  CHECK(s.syncInbox && s.syncSent);
  MailDatabase db;
  QString err;
  CHECK(db.open(data + "/sol-mail.db", &err));
  BackupService svc(db, s, data);
  const BackupReport r1 = svc.runBackupNow(now);
  std::cout << r1.summary().toStdString() << "\n";
  CHECK(r1.ok);
  CHECK(r1.fetched == 4 && r1.imported == 4 && r1.duplicates == 0);
  CHECK(r1.exportedMails == 4);
  CHECK(r1.exportedAttachments == 6);
  CHECK(r1.reusedAttachments == 0);
  CHECK(countFiles(backupDir + "/mail", ".eml") == 4);
  CHECK(countFiles(backupDir + "/attachments") == 6);
  CHECK(QFile::exists(backupDir + "/db/sol-mail-snapshot.sqlite"));
  CHECK(db.meta(QStringLiteral("last_backup_at")).toLongLong() == now);
  CHECK(db.pendingBackupMails().isEmpty());
  CHECK(db.folderCounts().value(QStringLiteral("Sent")) == 1);
  // Sent mail is in the backup and searchable through [받는사람].
  MailQuery mq;
  mq.to = QStringLiteral("박대리");
  CHECK(db.listMails(mq).size() == 1);
  CHECK(db.listMails(mq).first().folder == QStringLiteral("Sent"));

  // Second run: nothing new -> zero duplicate exports.
  const BackupReport r2 = svc.runBackupNow(now + 1000);
  CHECK(r2.ok && r2.imported == 0 && r2.exportedMails == 0);
  CHECK(r2.exportedAttachments == 0 && r2.reusedAttachments == 0);

  // New mail arrives -> only it is imported/exported.
  writeFile(emlDir + "/followup.eml", sample::emlFollowUp(now + 2500),
            now + 2500);
  const BackupReport r3 = svc.runBackupNow(now + 5000);
  CHECK(r3.ok && r3.fetched == 1 && r3.imported == 1);
  CHECK(r3.exportedMails == 1 && r3.exportedAttachments == 0);
  CHECK(countFiles(backupDir + "/mail", ".eml") == 5);

  // Catch-up: PC off for 3 nights -> everything missed is backed up once.
  QTemporaryDir tmp2;
  const QString data2 = tmp2.path() + "/data";
  QDir().mkpath(data2);
  const QString eml2 = tmp2.path() + "/eml";
  const QString bk2 = tmp2.path() + "/backup";
  writeFile(eml2 + "/a.eml", sample::emlWaiting(t0), t0);
  AppSettings s2 = s;
  s2.emlFolder = eml2;
  s2.backupDir = bk2;
  MailDatabase db2;
  CHECK(db2.open(data2 + "/sol-mail.db", &err));
  BackupService svc2(db2, s2, data2);
  CHECK(svc2.runBackupNow(now).imported == 1);
  writeFile(eml2 + "/b.eml", sample::emlNotice(now + 1000), now + 1000);
  writeFile(eml2 + "/Sent/c.eml", sample::emlSent(now + 2000), now + 2000);
  const qint64 threeDays = now + 3LL * 24 * 3600 * 1000;
  const BackupReport r4 = svc2.runBackupNow(threeDays);
  CHECK(r4.ok && r4.fetched == 2 && r4.imported == 2);
  CHECK(r4.exportedMails == 2);
  CHECK(countFiles(bk2 + "/mail", ".eml") == 3);

  runBackupCliTests();
  runCompressedBackupTests();
  runBackupResilienceTests();
  runBackupCancelFailTests();
  runBackupCheckpointTests();
  runExportVerifyTests();
  runExportShortReadTests();
  runExportBatchTests();
  return finishTest("sol_backup_tests");
}
