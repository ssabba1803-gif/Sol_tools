#include "session/ChatSession.h"

#include "agent/AgentRun.h"
#include "core/ChatStore.h"

void ChatSession::onDelta(const QString& text) {
  if (!m_streaming) {
    return;
  }
  m_currentText += text;
  emit assistantDelta(m_currentId, text);
}

void ChatSession::onStepBoundary(const QString& cleanedText) {
  if (!m_streaming) {
    return;
  }
  emit assistantStepFinished(m_currentId, cleanedText);
  m_currentId = m_nextId++;
  m_currentText.clear();
  emit assistantStarted(m_currentId);
}

void ChatSession::onAgentFinished(const QString& finalText, bool aborted,
                                  bool error, const QString& errorMessage) {
  if (!m_streaming) {
    return;
  }
  m_currentText = finalText;
  if (error) {
    emit assistantError(m_currentId,
                        errorMessage.isEmpty()
                            ? QStringLiteral("요청에 실패했습니다.")
                            : errorMessage);
    finishStream(false, true);
    return;
  }
  emit assistantSetText(m_currentId, finalText);
  finishStream(aborted, false);
}

void ChatSession::onToolAdded(int toolId, const QString& summary,
                              const QString& detail, bool confirmNeeded) {
  emit toolAdded(toolId, summary, detail, confirmNeeded);
}

void ChatSession::onToolUpdated(int toolId, const ToolResult& result) {
  emit toolUpdated(toolId, result);
}

void ChatSession::onToolDecided(int toolId, const QString& status) {
  emit toolDecided(toolId, status);
}

void ChatSession::finishStream(bool aborted, bool error) {
  m_streaming = false;
  const bool deleted = m_discarded.contains(m_convo.id);
  const bool keepText = !error && !deleted && !m_currentText.isEmpty();
  if (keepText) {
    m_convo.messages.append({QStringLiteral("assistant"), m_currentText});
  }
  bool saveFailed = false;
  if (!error && !deleted) {
    m_convo.updated = QDateTime::currentDateTime();
    saveFailed = !m_store->save(m_convo);
  }
  if (saveFailed) {
    emit notice(QStringLiteral(
        "대화 기록을 저장하지 못했습니다 — 저장 폴더의 쓰기 권한을 "
        "확인하세요."));
  }
  emit assistantFinished(m_currentId, aborted, error);
  pump();
}
