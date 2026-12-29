#include "ui/MainWindow.h"

#include "session/ChatSession.h"
#include "ui/ChatView.h"

void MainWindow::wireToolSignals() {
  connect(m_session, &ChatSession::assistantSetText, this,
          [this](int id, const QString& text) {
            const int viewId = m_viewIds.value(id, -1);
            if (viewId >= 0) {
              m_chat->setAssistantText(viewId, text);
            }
          });
  connect(m_session, &ChatSession::assistantStepFinished, this,
          [this](int id, const QString& cleanedText) {
            const int viewId = m_viewIds.value(id, -1);
            if (viewId >= 0) {
              m_chat->finishAssistantStep(viewId, cleanedText);
            }
          });
  connect(m_session, &ChatSession::toolAdded, this,
          [this](int toolId, const QString& summary, const QString& detail,
                 bool confirmNeeded) {
            const int viewId =
                m_chat->addToolCard(toolId, summary, detail, confirmNeeded);
            m_toolViews.insert(toolId, viewId);
            updateActivity();
          });
  connect(m_session, &ChatSession::toolUpdated, this,
          [this](int toolId, const ToolResult& result) {
            const int viewId = m_toolViews.value(toolId, -1);
            if (viewId >= 0) {
              m_chat->updateToolCard(viewId, result);
            }
            updateActivity();
          });
  connect(m_session, &ChatSession::toolDecided, this,
          [this](int toolId, const QString& status) {
            const int viewId = m_toolViews.value(toolId, -1);
            if (viewId >= 0) {
              m_chat->decideToolCard(viewId, status);
            }
          });
  connect(m_session, &ChatSession::notice, this,
          [this](const QString& text) { m_chat->addNotice(text); });
  connect(m_chat, &ChatView::toolRunClicked, this, [this](int toolId) {
    Q_UNUSED(toolId);
    m_session->approveTool();
  });
  connect(m_chat, &ChatView::toolCancelClicked, this, [this](int toolId) {
    Q_UNUSED(toolId);
    m_session->rejectTool();
  });
  connect(m_chat, &ChatView::toolUndoClicked, this, [this](int toolId) {
    QString msg;
    const bool ok = m_session->undoTool(toolId, &msg);
    const int viewId = m_toolViews.value(toolId, -1);
    if (viewId >= 0) {
      m_chat->undoMarkToolCard(viewId, msg);
    }
    const QString prefix =
        ok ? QStringLiteral("↩ ") : QStringLiteral("⚠ ");
    m_chat->addNotice(prefix + msg);
  });
}
