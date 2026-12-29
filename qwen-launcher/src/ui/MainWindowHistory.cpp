#include "ui/MainWindow.h"

#include <QTimer>

#include "core/ChatStore.h"
#include "session/ChatSession.h"
#include "ui/ChatView.h"
#include "ui/InputBar.h"
#include "ui/SettingsDrawer.h"

void MainWindow::refreshConversations() {
  m_drawer->setConversations(m_store->list(), m_session->conversation().id);
}

void MainWindow::onNewChat() {
  const bool busy = m_session->isStreaming() || m_session->queueSize() > 0;
  if (busy && !m_newChatArmed) {
    m_newChatArmed = true;
    m_chat->addNotice(QStringLiteral(
        "응답 중입니다 — 새 대화를 시작하면 지금 응답이 중단됩니다. "
        "✎를 한 번 더 누르면 새 대화를 시작합니다."));
    m_newChatTimer->start(3000);
    return;
  }
  m_newChatArmed = false;
  m_session->newConversation();
  m_pending.clear();
  syncAttachmentLabels();
  m_input->clear();
  refreshConversations();
}

void MainWindow::onConversationOpen(const QString& id) {
  if (!m_session->loadConversation(id)) {
    m_chat->addNotice(QStringLiteral("대화 기록을 불러올 수 없습니다"));
  }
}

void MainWindow::onConversationDelete(const QString& id) {
  const bool wasCurrent = (id == m_session->conversation().id);
  // Abort any running stream/tool first so finishStream cannot save the
  // deleted conversation back from disk.
  m_session->discardConversation(id);
  m_store->remove(id);
  if (wasCurrent) {
    m_pending.clear();
    syncAttachmentLabels();
  }
  refreshConversations();
}

void MainWindow::onDeleteAllConversations() {
  m_newChatArmed = false;
  m_session->discardConversation(m_session->conversation().id);
  m_pending.clear();
  syncAttachmentLabels();
  const int removed = m_store->removeAll();
  refreshConversations();
  m_chat->addNotice(
      QStringLiteral("모든 대화 기록을 삭제했습니다 (%1개)").arg(removed));
}
