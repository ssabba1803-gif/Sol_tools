#include "ui/AiChatDrawer.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"
#include "ui/MailPreview.h"

// v1.5 one-click follow-up flag ("고정"): local DB column only, the Outlook
// original is never touched.
void MainWindow::onFlagToggleRequested(qint64 id, bool flag) {
  if (id <= 0) {
    return;
  }
  toggleFlags(QVector<qint64>{id}, flag);
}

void MainWindow::toggleFlags(const QVector<qint64>& ids, bool flag) {
  if (ids.isEmpty()) {
    return;
  }
  m_db.setFlaggedState(ids, flag);
  for (qint64 id : ids) {
    m_list->setFlaggedState(id, flag);
    if (id == m_currentMailId) {
      m_preview->setFlagged(flag);
    }
  }
  setStatus(QStringLiteral("%1통을 %2")
                .arg(ids.size())
                .arg(flag ? QStringLiteral("고정(★)으로 표시")
                          : QStringLiteral("고정 해제")));
  updateAiChatContext();
  if (m_flaggedOnly) {
    reloadList();
  }
}

void MainWindow::toggleSelectedFlags() {
  const QVector<qint64> ids = m_list->selectedMailIds();
  if (ids.isEmpty()) {
    return;
  }
  bool anyUnflagged = false;
  for (qint64 id : ids) {
    if (!m_db.getMail(id).row.flagged) {
      anyUnflagged = true;
      break;
    }
  }
  toggleFlags(ids, anyUnflagged);
}

// AI commands act on the current selection, or the open mail when the list
// selection is empty.
QVector<qint64> MainWindow::aiChatTargetIds() const {
  QVector<qint64> ids;
  if (m_list) {
    ids = m_list->selectedMailIds();
  }
  if (ids.isEmpty() && m_currentMailId > 0) {
    ids.append(m_currentMailId);
  }
  return ids;
}
