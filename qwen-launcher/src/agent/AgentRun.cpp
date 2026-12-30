#include "agent/AgentRun.h"

#include <QDir>
#include <QJsonObject>

#include "agent/AgentProtocol.h"
#include "agent/AgentTools.h"
#include "core/PromptBuilder.h"
#include "net/ChatClient.h"

AgentRun::AgentRun(ChatClient* client, AgentTools* tools, QObject* parent)
    : QObject(parent), m_client(client), m_tools(tools) {
  connect(m_client, &ChatClient::delta, this, &AgentRun::onClientDelta);
  connect(m_client, &ChatClient::streamFinished, this,
          &AgentRun::onClientFinished);
  connect(m_client, &ChatClient::streamError, this, &AgentRun::onClientError);
  connect(m_tools, &AgentTools::finished, this, &AgentRun::onToolFinished);
}

QString AgentRun::systemPrompt() const {
  const QString base = api::effectiveSystemPrompt(m_settings);
  const bool hasSsh = !m_settings.sshHost.trimmed().isEmpty();
  return base + agentp::protocolPrompt(m_settings.maxAutoSteps,
                                       m_settings.autoMode, hasSsh);
}

void AgentRun::start(const AppSettings& settings,
                     const QVector<ChatMessage>& prior,
                     const QString& userText, const QStringList& images) {
  m_settings = settings;
  m_prior = api::sliceHistory(prior, settings.maxHistoryTurns);
  m_work.clear();
  m_work.append({QStringLiteral("user"), userText, images});
  m_step = 0;
  m_pendingId = -1;
  m_stepText.clear();
  m_lastClean.clear();
  m_active = true;
  m_cancelled = false;
  m_waitingConfirm = false;
  m_toolRunning = false;
  const bool emptyDir = settings.workDir.trimmed().isEmpty();
  const QString rawRoot =
      emptyDir ? QDir::currentPath() : settings.workDir.trimmed();
  const QString root = QDir::cleanPath(QDir(rawRoot).absolutePath());
  m_tools->setRoot(root);
  m_tools->setSsh(settings.sshHost, settings.pathMap);
  m_tools->setAutoMode(settings.autoMode);
  if (emptyDir) {
    emit notice(QStringLiteral(
                    "작업 폴더가 비어 있어 현재 폴더(%1)를 사용합니다 — "
                    "⚙ 실행 모드에서 지정할 수 있습니다.")
                    .arg(root));
  }
  requestStep();
}

void AgentRun::requestStep() {
  m_stepText.clear();
  m_lastClean.clear();
  QVector<ChatMessage> msgs = m_prior;
  msgs += m_work;
  const QJsonObject body =
      api::buildBodyWithSystem(m_settings, systemPrompt(), msgs);
  m_client->streamChat(m_settings.baseUrl, m_settings.apiKey, body);
}

void AgentRun::onClientDelta(const QString& text) {
  if (!m_active) {
    return;
  }
  m_stepText += text;
  emit delta(text);
}

void AgentRun::onClientFinished(bool aborted) {
  if (!m_active) {
    return;
  }
  ++m_step;
  if (aborted || m_cancelled) {
    completeTurn(m_stepText, true, false, QString());
    return;
  }
  const bool hasFence = m_stepText.contains(QLatin1String("```tool"));
  const ToolCall call = agentp::parseToolCall(m_stepText);
  if (call.valid) {
    beginTool(call);
    return;
  }
  if (hasFence) {
    emit notice(QStringLiteral(
                    "도구 요청 형식이 올바르지 않아 일반 답변으로 처리합니다: %1")
                    .arg(call.error));
  }
  const QString text =
      hasFence ? agentp::stripToolBlock(m_stepText) : m_stepText;
  completeTurn(text, false, false, QString());
}

void AgentRun::onClientError(const QString& message) {
  if (!m_active) {
    return;
  }
  completeTurn(QString(), false, true, message);
}

void AgentRun::shutdown() {
  m_active = false;
  m_waitingConfirm = false;
  m_toolRunning = false;
  m_cancelled = true;
  if (m_client) {
    m_client->disconnect(this);
  }
  if (m_tools) {
    m_tools->disconnect(this);
  }
  if (m_tools && m_tools->isBusy()) {
    m_tools->cancel();
  }
  if (m_client && m_client->isStreaming()) {
    m_client->abort();
  }
}

void AgentRun::completeTurn(const QString& finalText, bool aborted,
                            bool error, const QString& errMsg) {
  if (!m_active) {
    return;
  }
  m_active = false;
  m_waitingConfirm = false;
  m_toolRunning = false;
  emit finished(finalText, aborted, error, errMsg);
}
