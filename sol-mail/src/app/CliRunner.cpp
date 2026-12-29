#include <QCoreApplication>
#include <QDateTime>
#include <QTemporaryDir>
#include <iostream>

#include "app/CliRunner.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/AttachmentStore.h"
#include "core/BackupService.h"
#include "core/CleanupService.h"
#include "core/MailDatabase.h"
#include "core/SchedulePhrase.h"
#include "core/SchedulePolicy.h"

namespace {

void applyOverrides(AppSettings* s, const CliOptions& c) {
  if (!c.emlDir.isEmpty()) {
    s->emlFolder = c.emlDir;
    s->sourceKind = QStringLiteral("eml");
  }
  if (!c.backupDir.isEmpty()) {
    s->backupDir = c.backupDir;
  }
}

int runCommand(const CliOptions& c) {
  AppSettings s = AppSettings::load(apppaths::settingsPath());
  applyOverrides(&s, c);
  const PhraseResult pr = applySchedulePhrase(c.command, &s);
  if (!pr.changed) {
    std::cout << "command failed: " << pr.message.toStdString() << "\n";
    return 2;
  }
  s.save(apppaths::settingsPath());
  QString msg;
  schedule::applyWindowsTasks(s, QCoreApplication::applicationFilePath(), &msg);
  std::cout << pr.message.toStdString() << "\n" << msg.toStdString() << "\n";
  return 0;
}

}  // namespace

int runHeadless(const CliOptions& c) {
  AppSettings s = AppSettings::load(apppaths::settingsPath());
  applyOverrides(&s, c);
  if (c.hasCommand) {
    return runCommand(c);
  }
  if (c.printSchedule) {
    const QString exe = QStringLiteral("sol-mail.exe");
    std::cout << "backup: "
              << schedule::backupSchtasksCommand(s, exe).toStdString() << "\n";
    std::cout << "scan: "
              << schedule::weeklySchtasksCommand(s, exe).toStdString() << "\n";
    const QString next =
        schedule::nextBackupAt(s, QDateTime::currentMSecsSinceEpoch());
    std::cout << "next_backup=" << next.toStdString() << "\n";
    return 0;
  }
  MailDatabase db;
  QString err;
  if (!db.open(apppaths::dbPath(), &err)) {
    std::cout << "failed: db open: " << err.toStdString() << "\n";
    return 1;
  }
  if (c.backupNow) {
    BackupService svc(db, s, apppaths::dataDir());
    const BackupReport rep = svc.runBackupNow();
    std::cout << rep.summary().toStdString() << "\n";
    return rep.ok ? 0 : 1;
  }
  AttachmentStore store(apppaths::attachmentsDir());
  CleanupService cs(db, store);
  const int n = cs.scanAndStore(QDateTime::currentMSecsSinceEpoch());
  std::cout << "weekly cleanup scan ok: candidates=" << n << "\n";
  return 0;
}

int runSelfTest() {
  QTemporaryDir tmp;
  if (!tmp.isValid()) {
    std::cerr << "self-test: temp dir failed\n";
    return 2;
  }
  apppaths::setDataDirOverride(tmp.path());
  const AppSettings d = AppSettings::load(apppaths::settingsPath());
  const bool okDefaults =
      d.sourceKind == QStringLiteral("eml") &&
      d.backupPeriod == QStringLiteral("daily") &&
      d.backupTime == QStringLiteral("00:00") &&
      d.weeklyScanTime == QStringLiteral("06:00") && !d.importantToast &&
      d.syncInbox && d.syncSent &&
      d.listMode == QStringLiteral("ai") && d.sidebarOpen && !d.thinking &&
      d.timeoutSec == 30;
  if (!okDefaults) {
    std::cerr << "self-test: bad defaults\n";
    return 3;
  }
  MailDatabase db;
  QString err;
  if (!db.open(apppaths::dbPath(), &err)) {
    std::cerr << "self-test: db open failed\n";
    return 4;
  }
  db.setMeta(QStringLiteral("self_test"), QStringLiteral("ok"));
  if (db.meta(QStringLiteral("self_test")) != QStringLiteral("ok")) {
    std::cerr << "self-test: meta roundtrip failed\n";
    return 5;
  }
  std::cout << "sol-mail self-test: OK (defaults OK, importantToast OFF, "
               "sync INBOX+Sent ON, db roundtrip OK)\n";
  return 0;
}
