#include "agent/AgentRun.h"

#include "agent/AgentProtocol.h"
#include "agent/AgentTools.h"
#include "net/ChatClient.h"

void AgentRun::beginTool(const ToolCall& call) {
  const int toolId = m_nextToolId++;
  m_pendingId = toolId;
  m_pending = call;
  m_pendingRaw = m_stepText;
  m_lastClean = agentp::stripToolBlock(m_stepText);
  emit stepBoundary(m_lastClean);
  const QString summary = agentp::toolSummary(call);
  const QString detail = m_tools->preview(call);
  const bool confirm = !m_settings.autoMode;
  emit toolAdded(toolId, summary, detail, confirm);
  if (confirm) {
    m_waitingConfirm = true;
    return;
  }
  runPending();
}

void AgentRun::runPending() {
  m_waitingConfirm = false;
  m_toolRunning = true;
  m_tools->run(m_pendingId, m_pending);
}

void AgentRun::approve() {
  if (!m_active || !m_waitingConfirm) {
    return;
  }
  runPending();
}

void AgentRun::reject() {
  if (!m_active || !m_waitingConfirm) {
    return;
  }
  m_waitingConfirm = false;
  emit toolDecided(m_pendingId,
                   QStringLiteral("취소됨 · 실행하지 않았습니다"));
  const QString msg = QStringLiteral("도구 실행을 취소했습니다.");
  const QString finalText = m_lastClean.isEmpty()
                                ? msg
                                : m_lastClean + QStringLiteral("\n\n") + msg;
  completeTurn(finalText, true, false, QString());
}

void AgentRun::cancel() {
  if (!m_active) {
    return;
  }
  m_cancelled = true;
  if (m_waitingConfirm) {
    m_waitingConfirm = false;
    emit toolDecided(m_pendingId, QStringLiteral("중단됨 · 실행하지 않음"));
    completeTurn(m_stepText, true, false, QString());
    return;
  }
  if (m_toolRunning) {
    m_tools->cancel();
    return;
  }
  if (m_client->isStreaming()) {
    m_client->abort();
    return;
  }
  completeTurn(m_stepText, true, false, QString());
}

void AgentRun::abortSilently() {
  m_active = false;
  m_waitingConfirm = false;
  m_toolRunning = false;
  m_cancelled = true;
  if (m_tools->isBusy()) {
    m_tools->cancel();
  }
  if (m_client->isStreaming()) {
    m_client->abort();
  }
}

bool AgentRun::undoTool(int toolId, QString* message) {
  return m_tools->undo(toolId, message);
}

void AgentRun::onToolFinished(int toolId, const ToolResult& result) {
  if (!m_active || toolId != m_pendingId) {
    return;
  }
  m_toolRunning = false;
  emit toolUpdated(toolId, result);
  m_work.append({QStringLiteral("assistant"), m_pendingRaw});
  const QString state = result.ok ? QStringLiteral("성공")
                                  : (result.cancelled ? QStringLiteral("중단")
                                                      : QStringLiteral("실패"));
  QString res = QStringLiteral("[도구 결과: %1 · %2]\n").arg(result.tool, state);
  res += result.compressed.isEmpty() ? result.output : result.compressed;
  if (!result.changedFiles.isEmpty()) {
    res += QStringLiteral("\n[변경 파일] ") +
           result.changedFiles.join(QStringLiteral(", "));
  }
  m_work.append({QStringLiteral("user"), res});
  if (result.cancelled || m_cancelled) {
    completeTurn(QStringLiteral("■ 중단되었습니다."), true, false, QString());
    return;
  }
  if (m_step >= m_settings.maxAutoSteps) {
    emit notice(QStringLiteral(
                    "자율 실행이 최대 %1스텝에 도달해 여기서 멈췄습니다.")
                    .arg(m_settings.maxAutoSteps));
    completeTurn(QStringLiteral(
                     "도구 실행을 %1스텝까지 진행했습니다. 계속하려면 "
                     "\"계속\"이라고 보내세요.")
                     .arg(m_step),
                 false, false, QString());
    return;
  }
  requestStep();
}
