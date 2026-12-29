#include "ui/MainWindow.h"

#include <QTimer>

#include "session/ChatSession.h"
#include "ui/ChatView.h"
#include "ui/TitleBar.h"

void MainWindow::onUserAdded(int id, const QString& text,
                             const QStringList& chips, bool queued) {
  const int viewId = m_chat->addUserMessage(text, chips, queued);
  m_viewIds.insert(id, viewId);
  m_lastUserViewId = viewId;
  updateActivity();
}

void MainWindow::onUserDequeued(int id) {
  const int viewId = m_viewIds.value(id, -1);
  if (viewId >= 0) {
    m_chat->clearQueuedChip(viewId);
  }
  updateActivity();
}

void MainWindow::onAssistantStarted(int id) {
  const int viewId = m_chat->addAssistantMessage();
  m_viewIds.insert(id, viewId);
  m_gotFirstToken = false;
  m_streamTimer.start();
  if (m_activityTimer) {
    m_activityTimer->start();
  }
  updateActivity();
}

void MainWindow::onAssistantDelta(int id, const QString& delta) {
  const int viewId = m_viewIds.value(id, -1);
  if (viewId < 0) {
    return;
  }
  m_chat->appendAssistant(viewId, delta);
  m_gotFirstToken = true;
  updateActivity();
}

void MainWindow::onAssistantFinished(int id, bool aborted, bool error) {
  const int viewId = m_viewIds.value(id, -1);
  if (viewId >= 0) {
    m_chat->finishAssistant(viewId, aborted, error);
  }
  if (m_activityTimer) {
    m_activityTimer->stop();
  }
  if (!error) {
    m_connFailed = false;
    updateConnState();
  }
  updateBusy();
  updateActivity();
  if (!aborted && !error) {
    notifyDone(true);
  }
  refreshConversations();
}

void MainWindow::onAssistantError(int id, const QString& message) {
  const int viewId = m_viewIds.value(id, -1);
  if (viewId >= 0) {
    m_chat->setAssistantError(viewId, message);
  }
  if (m_lastUserViewId >= 0) {
    m_chat->setUserFailed(m_lastUserViewId);
  }
  if (!m_settings.baseUrl.trimmed().isEmpty()) {
    m_connFailed = true;
    updateConnState();
  }
}

void MainWindow::onConversationLoaded() {
  m_chat->clearAll();
  m_viewIds.clear();
  m_toolViews.clear();
  m_lastUserViewId = -1;
  const Conversation& c = m_session->conversation();
  for (const ChatMessage& m : c.messages) {
    if (m.role == QLatin1String("user")) {
      m_chat->addUserMessage(m.text, {}, false);
      continue;
    }
    m_chat->addAssistantFilled(m.text);
  }
  if (m_activityTimer) {
    m_activityTimer->stop();
  }
  updateBusy();
  updateActivity();
  refreshConversations();
}
