#include <QDateTime>
#include <QMetaObject>
#include <QThread>

#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/BackupService.h"
#include "core/MailDatabase.h"
#include "core/MailSourceFactory.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

// Backup runs in a worker thread with its own SQLite connection (WAL) so
// Outlook COM scans of thousands of mails never freeze the UI.
void MainWindow::onBackupNow() {
  if (m_outlookSyncing) {
    m_drawer->setBackupStatus(
        false, QStringLiteral("Outlook 동기화 중입니다. 잠시 후 다시 시도하세요."));
    return;
  }
  if (!beginBusy()) {
    return;
  }
  m_settings = mergedSettings(m_drawer->collect());
  m_settings.save(apppaths::settingsPath());
  m_ai.setConfig(m_settings);
  m_drawer->setBackupStatus(true, QStringLiteral("백업 중…"));
  setStatus(QStringLiteral("백업 중…"));
  onSyncProgress(QStringLiteral("백업 준비 중…"));
  const AppSettings s = m_settings;
  const QString dataDir = apppaths::dataDir();
  const QString dbPath = apppaths::dbPath();
  QThread* th = QThread::create([this, s, dataDir, dbPath]() {
    MailDatabase db;
    BackupReport rep;
    if (db.open(dbPath)) {
      BackupService svc(db, s, dataDir);
      svc.setProgress([this](const QString& msg) {
        QMetaObject::invokeMethod(
            this, [this, msg]() { onSyncProgress(msg); }, Qt::QueuedConnection);
      });
      rep = svc.runBackupNow();
      db.close();
    } else {
      rep.error = db.lastError();
    }
    QMetaObject::invokeMethod(
        this, [this, rep]() { onBackupDone(rep); }, Qt::QueuedConnection);
  });
  m_backupThread = th;
  connect(th, &QThread::finished, this, [this, th]() {
    if (m_backupThread == th) {
      m_backupThread = nullptr;
    }
    th->deleteLater();
  });
  th->start();
}

void MainWindow::onSyncProgress(const QString& msg) {
  setStatus(msg);
  m_drawer->setBackupStatus(true, msg);
}

void MainWindow::onBackupDone(const BackupReport& rep) {
  QString msg;
  if (rep.canceled) {
    msg = rep.summary();
  } else if (rep.ok) {
    msg = QStringLiteral("백업 완료: 메일 %1통 내보냄 · 신규 첨부 %2 · "
                         "재사용 %3")
              .arg(rep.exportedMails)
              .arg(rep.exportedAttachments)
              .arg(rep.reusedAttachments);
  } else {
    msg = rep.summary();
  }
  const bool ok = rep.ok && !rep.canceled;
  m_drawer->setBackupStatus(ok, msg);
  setStatus(rep.ok ? msg : QStringLiteral("백업 실패 — ") + rep.summary());
  // The Naver panel also shows backup progress/result in its account tab.
  if (isNaverImapKind(m_settings.sourceKind)) {
    m_drawer->setAccountStatus(ok, msg);
  }
  refreshSidebar();
  reloadList();
  refreshBanner();
  enqueueUnclassified();
  endBusy();
}
