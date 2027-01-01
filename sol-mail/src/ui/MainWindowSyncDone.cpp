#include <QDateTime>

#include "core/AppSettings.h"
#include "core/MailImporter.h"
#include "core/MailSource.h"
#include "core/MailSourceFactory.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

namespace {

void importFetchedDone(MailDatabase& db, AttachmentStore& store,
                       const QVector<RawMail>& mails) {
  MailImporter imp(db, store);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  db.begin();
  for (const RawMail& r : mails) {
    imp.importMail(r, now);
  }
  db.commit();
}

}  // namespace

// Server sync finished (Classic Outlook / Naver IMAP). Mails fetched before a
// folder or per-mail failure are still imported; a partial problem is shown
// with the count instead of throwing the already-downloaded mails away.
void MainWindow::onServerFetchDone(const FetchResult& fr) {
  m_outlookSyncing = false;
  const bool naver = isNaverImapKind(m_settings.sourceKind);
  const QString label = naver ? QStringLiteral("네이버 IMAP")
                              : QStringLiteral("Outlook");
  const bool hadMails = !fr.mails.isEmpty();
  const QString problem = fr.error.trimmed();
  const bool complete = problem.isEmpty() && fr.failed == 0;
  if (hadMails) {
    importFetchedDone(m_db, *m_store, fr.mails);
    refreshSidebar();
    reloadList();
    enqueueUnclassified();
  }
  // Advance the incremental-sync checkpoint only after a complete run: a
  // partial failure keeps the old timestamp so the next sync re-requests
  // the missed range instead of skipping past it forever.
  if (hadMails && complete) {
    const QString syncMeta = naver ? QStringLiteral("naver_last_sync_at")
                                   : QStringLiteral("outlook_last_sync_at");
    m_db.setMeta(syncMeta,
                 QString::number(QDateTime::currentMSecsSinceEpoch()));
  }
  if (!problem.isEmpty() && !hadMails) {
    const QString msg = label + QStringLiteral(" 동기화 실패 — ") + problem;
    setStatus(msg);
    m_drawer->setAccountStatus(false, msg);
    m_drawer->setBackupStatus(false, problem);
    reloadList();
    return;
  }
  if (!problem.isEmpty()) {
    const QString msg = label + QStringLiteral(" 일부 동기화 — %1통 가져옴 · ")
                                    .arg(fr.mails.size()) + problem;
    setStatus(msg);
    m_drawer->setAccountStatus(false, msg);
    return;
  }
  if (hadMails) {
    const QString msg = label + QStringLiteral(" 동기화 완료 — %1통 가져옴")
                                    .arg(fr.mails.size());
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
