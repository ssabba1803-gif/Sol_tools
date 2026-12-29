#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>

#include "core/AppPaths.h"
#include "core/AttachmentStore.h"
#include "core/BackupService.h"
#include "core/CleanupService.h"
#include "core/SchedulePolicy.h"
#include "ui/CleanupDialog.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

bool MainWindow::beginBusy() {
  if (m_busy || QApplication::closingDown()) {
    return false;
  }
  m_busy = true;
  if (m_drawer) {
    m_drawer->setBusy(true);
  }
  if (m_cleanupDialog) {
    m_cleanupDialog->setEnabled(false);
  }
  return true;
}

void MainWindow::endBusy() {
  m_busy = false;
  if (m_drawer) {
    m_drawer->setBusy(false);
  }
  if (m_cleanupDialog) {
    m_cleanupDialog->setEnabled(true);
  }
}

void MainWindow::onBackupNow() {
  if (!beginBusy()) {
    return;
  }
  m_settings = mergedSettings(m_drawer->collect());
  m_settings.save(apppaths::settingsPath());
  m_ai.setConfig(m_settings);
  BackupService svc(m_db, m_settings, apppaths::dataDir());
  const BackupReport rep = svc.runBackupNow();
  if (rep.ok) {
    m_drawer->setBackupStatus(
        true, QStringLiteral("백업 완료: 메일 %1통 내보냄 · 신규 첨부 %2 · "
                             "재사용 %3 · 스냅샷 저장")
                  .arg(rep.exportedMails)
                  .arg(rep.exportedAttachments)
                  .arg(rep.reusedAttachments));
  } else {
    m_drawer->setBackupStatus(false, rep.summary());
  }
  refreshSidebar();
  reloadList();
  refreshBanner();
  enqueueUnclassified();
  endBusy();
}

void MainWindow::onInstallSchedule() {
  if (!beginBusy()) {
    return;
  }
  m_settings = mergedSettings(m_drawer->collect());
  QString msg;
  const bool ok = schedule::applyWindowsTasks(
      m_settings, QCoreApplication::applicationFilePath(), &msg);
  m_drawer->setBackupStatus(ok, msg);
  endBusy();
}

void MainWindow::onCleanupScan() {
  if (!beginBusy()) {
    return;
  }
  CleanupService svc(m_db, *m_store);
  const int n = svc.scanAndStore(QDateTime::currentMSecsSinceEpoch());
  m_drawer->setBackupStatus(
      true, QStringLiteral("정리 스캔 완료 — 후보 %1건").arg(n));
  refreshSidebar();
  refreshBanner();
  reloadList();
  endBusy();
}

void MainWindow::onCleanupBanner() {
  if (m_db.pendingCandidateCount() <= 0) {
    return;
  }
  if (!m_cleanupDialog) {
    m_cleanupDialog = new CleanupDialog(this);
    connect(m_cleanupDialog, &CleanupDialog::applyRequested, this,
            &MainWindow::onCleanupApply);
    connect(m_cleanupDialog, &CleanupDialog::dismissRequested, this,
            &MainWindow::onCleanupDismiss);
  }
  m_cleanupDialog->setCandidates(m_db.pendingCandidates());
  m_cleanupDialog->show();
  m_cleanupDialog->raise();
  m_cleanupDialog->activateWindow();
}

void MainWindow::onCleanupApply(qint64 id) {
  if (!beginBusy()) {
    return;
  }
  CleanupService svc(m_db, *m_store);
  const CleanupCandidate c = m_db.candidate(id);
  const ApplyReport rep =
      svc.apply(c, QDateTime::currentMSecsSinceEpoch());
  m_drawer->setBackupStatus(rep.ok, rep.message);
  if (m_cleanupDialog) {
    m_cleanupDialog->setCandidates(m_db.pendingCandidates());
  }
  refreshSidebar();
  refreshBanner();
  reloadList();
  endBusy();
}

void MainWindow::onCleanupDismiss(qint64 id) {
  if (!beginBusy()) {
    return;
  }
  CleanupService svc(m_db, *m_store);
  svc.dismiss(id);
  if (m_cleanupDialog) {
    m_cleanupDialog->setCandidates(m_db.pendingCandidates());
  }
  refreshSidebar();
  refreshBanner();
  reloadList();
  endBusy();
}
