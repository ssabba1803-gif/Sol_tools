#include <QDateTime>
#include <QLabel>
#include <QMetaObject>
#include <QThread>

#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/MailImporter.h"
#include "core/MailSource.h"
#include "core/MailSourceFactory.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

namespace {

void importFetched(MailDatabase& db, AttachmentStore& store,
                   const QVector<RawMail>& mails) {
  MailImporter imp(db, store);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  db.begin();
  for (const RawMail& r : mails) {
    imp.importMail(r, now);
  }
  db.commit();
}

// Re-scan the last few minutes on incremental sync so a mail delivered while
// the previous scan was running (or clock skew) is never missed; the
// importer de-duplicates by source key.
constexpr qint64 kSyncOverlapMs = 5 * 60 * 1000;

QString syncLabel(const QString& kind) {
  return isNaverImapKind(kind) ? QStringLiteral("네이버 IMAP")
                               : QStringLiteral("Outlook");
}

}  // namespace

void MainWindow::setStatus(const QString& text) {
  if (!m_statusBadge) {
    return;
  }
  const QString t = text.trimmed();
  m_statusBadge->setText(t);
  m_statusBadge->setVisible(!t.isEmpty());
}

// App start: .eml folders import synchronously (local disk, fast), while
// server sources (Classic Outlook COM / Naver IMAP) sync in a background
// thread so the window stays live.
void MainWindow::initialImport() {
  const QString kind = m_settings.sourceKind.trimmed().toLower();
  if (isServerSyncKind(kind)) {
    syncFromServerAsync(m_settings);
    return;
  }
  if (kind != QStringLiteral("eml")) {
    return;
  }
  if (m_settings.emlFolder.trimmed().isEmpty()) {
    return;
  }
  const FolderPolicy policy = folderPolicyFromSettings(m_settings);
  std::unique_ptr<IMailSource> src = createMailSource(m_settings);
  src->setSeenFilter([this](const QString& key) {
    return m_db.hasSourceKey(key);
  });
  const qint64 since =
      m_db.meta(QStringLiteral("last_backup_at")).toLongLong();
  const FetchResult fr = src->fetchSince(since, policy);
  if (fr.ok() && !fr.mails.isEmpty()) {
    importFetched(m_db, *m_store, fr.mails);
  }
}

void MainWindow::syncFromServerAsync(const AppSettings& s) {
  if (!isServerSyncKind(s.sourceKind) || m_outlookSyncing || m_busy) {
    return;
  }
  m_outlookSyncing = true;
  const FolderPolicy policy = folderPolicyFromSettings(s);
  const qint64 backupAt =
      m_db.meta(QStringLiteral("last_backup_at")).toLongLong();
  const QString syncMeta = isNaverImapKind(s.sourceKind)
                               ? QStringLiteral("naver_last_sync_at")
                               : QStringLiteral("outlook_last_sync_at");
  const qint64 syncAt = m_db.meta(syncMeta).toLongLong();
  qint64 since = qMax(backupAt, syncAt);
  if (since > 0) {
    since = qMax<qint64>(0, since - kSyncOverlapMs);
  }
  const QString label = syncLabel(s.sourceKind);
  const QString start = label + QStringLiteral(" 동기화 시작…");
  setStatus(start);
  m_drawer->setAccountStatus(true, start);
  QThread* th = QThread::create([this, s, policy, since]() {
    std::unique_ptr<IMailSource> src = createMailSource(s);
    src->setSeenFilter([this](const QString& key) {
      return m_db.hasSourceKey(key);
    });
    src->setProgress([this](const QString& msg) {
      QMetaObject::invokeMethod(
          this, [this, msg]() { onSyncProgress(msg); }, Qt::QueuedConnection);
    });
    const FetchResult fr = src->fetchSince(since, policy);
    QMetaObject::invokeMethod(
        this, [this, fr]() { onServerFetchDone(fr); }, Qt::QueuedConnection);
  });
  m_outlookThread = th;
  connect(th, &QThread::finished, this, [this, th]() {
    if (m_outlookThread == th) {
      m_outlookThread = nullptr;
    }
    th->deleteLater();
  });
  th->start();
}

void MainWindow::onServerFetchDone(const FetchResult& fr) {
  m_outlookSyncing = false;
  const QString label = syncLabel(m_settings.sourceKind);
  if (!fr.ok() && !fr.error.trimmed().isEmpty()) {
    const QString msg = label + QStringLiteral(" 동기화 실패 — ") + fr.error;
    setStatus(msg);
    m_drawer->setAccountStatus(false, msg);
    m_drawer->setBackupStatus(false, fr.error);
    return;
  }
  if (!fr.mails.isEmpty()) {
    importFetched(m_db, *m_store, fr.mails);
    const QString syncMeta = isNaverImapKind(m_settings.sourceKind)
                                 ? QStringLiteral("naver_last_sync_at")
                                 : QStringLiteral("outlook_last_sync_at");
    m_db.setMeta(syncMeta,
                 QString::number(QDateTime::currentMSecsSinceEpoch()));
    refreshSidebar();
    reloadList();
    enqueueUnclassified();
    const QString msg =
        label + QStringLiteral(" 동기화 완료 — %1통 가져옴").arg(fr.mails.size());
    setStatus(msg);
    m_drawer->setAccountStatus(true, msg);
    return;
  }
  const QString msg = label +
      QStringLiteral(" 동기화 완료 — 새 메일 0통 (이미 최신)");
  setStatus(msg);
  m_drawer->setAccountStatus(true, msg);
  reloadList();
}
