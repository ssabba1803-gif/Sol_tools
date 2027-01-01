#include <QDate>
#include <QDateTime>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>

#include "core/ListGrouping.h"
#include "core/MailImporter.h"
#include "core/MailSourceFactory.h"
#include "core/MailSource.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

QVector<qint64> MainWindow::cleanupCandidateMailIds() const {
  QVector<qint64> ids;
  for (const CleanupCandidate& c : m_db.pendingCandidates()) {
    for (qint64 id : c.mailIds) {
      if (!ids.contains(id)) {
        ids.append(id);
      }
    }
  }
  return ids;
}

MailQuery MainWindow::buildQuery() const {
  MailQuery q;
  const QString text = m_search->text().trimmed();
  if (m_scope == QStringLiteral("from")) {
    q.from = text;
  } else if (m_scope == QStringLiteral("to")) {
    q.to = text;
  } else {
    q.text = text;
  }
  if (q.from.isEmpty() && !m_aiFrom.isEmpty()) {
    q.from = m_aiFrom;
  }
  q.afterMs = m_aiAfterMs;
  q.beforeMs = m_aiBeforeMs;
  q.hasAttach = m_attachOnly;
  q.unreadOnly = m_unreadOnly;
  q.flaggedOnly = m_flaggedOnly;
  const QString key = m_sidebarKey;
  if (key.startsWith(QStringLiteral("folder:"))) {
    q.folder = key.mid(7);
  } else if (key.startsWith(QStringLiteral("prio:"))) {
    q.priority = key.mid(5).toInt();
  } else if (key == QStringLiteral("cleanup")) {
    q.onlyIds = cleanupCandidateMailIds();
  }
  q.limit = 500;
  return q;
}

void MainWindow::reloadList() {
  const MailQuery q = buildQuery();
  QElapsedTimer t;
  t.start();
  const QVector<MailRow> rows = m_db.listMails(q);
  const qint64 ms = t.elapsed();
  const QVector<MailGroup> groups =
      groupMails(rows, m_listMode, QDateTime::currentMSecsSinceEpoch());
  m_list->setGroups(groups);
  m_countBase = QStringLiteral("%1통 · %2ms").arg(rows.size()).arg(ms);
  m_countLabel->setText(m_countBase);
  updateAiChatContext();
}

void MainWindow::refreshSidebar() {
  SidebarCounts c;
  c.folders = m_db.folderCounts();
  c.inbox = c.folders.value(QStringLiteral("INBOX"));
  c.sent = c.folders.value(QStringLiteral("Sent"));
  c.deleted = c.folders.value(QStringLiteral("Deleted"));
  const QHash<int, int> pc = m_db.priorityCounts();
  c.now = pc.value(int(Priority::Now));
  c.waiting = pc.value(int(Priority::Waiting));
  c.info = pc.value(int(Priority::Info));
  c.total = m_db.countMails();
  c.cleanup = m_db.pendingCandidateCount();
  const QStringList extras = parseFolderList(m_settings.syncFolders);
  m_sidebar->setCounts(c, extras);
  m_sidebar->selectKey(m_sidebarKey);
}

void MainWindow::refreshBanner() {
  const int n = m_db.pendingCandidateCount();
  m_cleanupBanner->setVisible(n > 0);
  m_cleanupBanner->setText(
      QStringLiteral("🧹 월요 정리 브리핑 — 후보 %1건 (펼치기)").arg(n));
}

void MainWindow::onSidebarActivated(const QString& key) {
  m_sidebarKey = key;
  reloadList();
}

void MainWindow::onAttachChip(bool on) {
  m_attachOnly = on;
  reloadList();
}

void MainWindow::onUnreadChip(bool on) {
  m_unreadOnly = on;
  reloadList();
}

void MainWindow::onFlaggedChip(bool on) {
  m_flaggedOnly = on;
  reloadList();
}
