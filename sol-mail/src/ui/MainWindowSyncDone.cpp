#include <QDateTime>

#include "core/AppSettings.h"
#include "core/FetchedImport.h"
#include "core/ImapSource.h"
#include "core/MailDatabase.h"
#include "core/MailSource.h"
#include "core/MailSourceFactory.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

namespace {

QString joinProblem(const QString& a, const QString& b) {
  if (a.isEmpty()) {
    return b;
  }
  if (b.isEmpty()) {
    return a;
  }
  return a + QStringLiteral(" · ") + b;
}

QString withReason(const QString& head, const QString& detail) {
  if (detail.isEmpty()) {
    return head;
  }
  return head + QStringLiteral(": ") + detail;
}

QString localProblemText(const FetchedImportResult& r) {
  if (!r.began) {
    return withReason(QStringLiteral("로컬 DB 트랜잭션 시작 실패"), r.error);
  }
  if (!r.committed) {
    return withReason(QStringLiteral("로컬 저장 실패"), r.error);
  }
  if (r.failed > 0) {
    return QStringLiteral("로컬 저장 %1통 실패").arg(r.failed);
  }
  return QString();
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
  FetchedImportResult local;
  if (hadMails) {
    local = importFetchedMails(m_db, *m_store, fr.mails,
                               QDateTime::currentMSecsSinceEpoch());
  }
  // IMAP: a UID whose local import/commit failed goes back on the persisted
  // retry list so the next sync retries it even after the recent window
  // slides past it.
  const bool readd = naver && hadMails && !local.ok();
  const bool retrySaved =
      !readd || imapRetryReadd(m_db, fr.uidOrigins, local.failedIndexes);
  if (hadMails && local.committed) {
    refreshSidebar();
    reloadList();
    enqueueUnclassified();
  }
  const bool localOk = !hadMails || local.ok();
  const bool complete = problem.isEmpty() && fr.failed == 0 && localOk;
  // Advance the incremental-sync checkpoint only after a complete run: a
  // partial failure (remote or local) keeps the old timestamp so the next
  // sync re-requests the missed range instead of skipping past it forever.
  if (hadMails && complete) {
    const QString syncMeta = naver ? QStringLiteral("naver_last_sync_at")
                                   : QStringLiteral("outlook_last_sync_at");
    m_db.setMeta(syncMeta,
                 QString::number(QDateTime::currentMSecsSinceEpoch()));
  }
  QString localProblem =
      hadMails ? localProblemText(local) : QString();
  if (!retrySaved) {
    localProblem =
        joinProblem(localProblem, QStringLiteral("재시도 UID 목록 저장 실패"));
  }
  const QString allProblem = joinProblem(problem, localProblem);
  if (hadMails && (!local.began || !local.committed)) {
    const QString msg = label + QStringLiteral(" 동기화 실패 — ") + allProblem;
    setStatus(msg);
    m_drawer->setAccountStatus(false, msg);
    m_drawer->setBackupStatus(false, allProblem);
    reloadList();
    return;
  }
  if (!allProblem.isEmpty() && !hadMails) {
    const QString msg = label + QStringLiteral(" 동기화 실패 — ") + allProblem;
    setStatus(msg);
    m_drawer->setAccountStatus(false, msg);
    m_drawer->setBackupStatus(false, allProblem);
    reloadList();
    return;
  }
  if (!allProblem.isEmpty()) {
    const QString msg = label + QStringLiteral(" 일부 동기화 — %1통 가져옴 · ")
                                    .arg(fr.mails.size()) + allProblem;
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
