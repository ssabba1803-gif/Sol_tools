#pragma once

#include <QObject>
#include <QVector>

#include "agent/AgentTypes.h"
#include "core/ChatTypes.h"
#include "core/Settings.h"

class AgentTools;
class ChatClient;

// One user turn driven by the Qwen tool protocol (confirm = manual, auto =
// up to maxAutoSteps automatic tool rounds).
class AgentRun : public QObject {
  Q_OBJECT
 public:
  AgentRun(ChatClient* client, AgentTools* tools, QObject* parent = nullptr);

  void start(const AppSettings& settings, const QVector<ChatMessage>& prior,
             const QString& userText,
             const QStringList& images = QStringList());
  void approve();
  void reject();
  void cancel();
  void abortSilently();
  void shutdown();
  bool undoTool(int toolId, QString* message);
  bool isActive() const { return m_active; }
  bool isWaitingConfirm() const { return m_waitingConfirm; }
  bool isToolRunning() const { return m_toolRunning; }

 signals:
  void delta(const QString& text);
  void stepBoundary(const QString& cleanedText);
  void toolAdded(int toolId, const QString& summary, const QString& detail,
                 bool confirmNeeded);
  void toolUpdated(int toolId, const ToolResult& result);
  void toolDecided(int toolId, const QString& status);
  void notice(const QString& text);
  void finished(const QString& finalText, bool aborted, bool error,
                const QString& errorMessage);

 private slots:
  void onClientDelta(const QString& text);
  void onClientFinished(bool aborted);
  void onClientError(const QString& message);
  void onToolFinished(int toolId, const ToolResult& result);

 private:
  void requestStep();
  void beginTool(const ToolCall& call);
  void runPending();
  void completeTurn(const QString& finalText, bool aborted, bool error,
                    const QString& errMsg);
  QString systemPrompt() const;

  ChatClient* m_client = nullptr;
  AgentTools* m_tools = nullptr;
  AppSettings m_settings;
  QVector<ChatMessage> m_prior;
  QVector<ChatMessage> m_work;
  QString m_stepText;
  QString m_lastClean;
  QString m_pendingRaw;
  ToolCall m_pending;
  int m_step = 0;
  int m_nextToolId = 1;
  int m_pendingId = -1;
  bool m_active = false;
  bool m_waitingConfirm = false;
  bool m_cancelled = false;
  bool m_toolRunning = false;
};
