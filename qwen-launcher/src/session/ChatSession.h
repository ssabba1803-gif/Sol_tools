#pragma once

#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include "agent/AgentRun.h"
#include "agent/AgentTypes.h"
#include "core/ChatTypes.h"
#include "core/Settings.h"

class AgentTools;
class ChatClient;
class ChatStore;

// Queue + turn orchestration, independent of widgets (easy to test).
class ChatSession : public QObject {
  Q_OBJECT
 public:
  ChatSession(ChatClient* client, ChatStore* store, QObject* parent = nullptr);
  ~ChatSession() override;

  void setSettings(const AppSettings* settings) { m_settings = settings; }
  void newConversation();
  // Drops a deleted conversation without saving it back (no resurrection).
  void discardConversation(const QString& id);
  void shutdown();
  bool loadConversation(const QString& id);
  void send(const QString& display, const QString& content,
            const QStringList& chips,
            const QStringList& images = QStringList());
  void stop();
  void approveTool() { m_agent->approve(); }
  void rejectTool() { m_agent->reject(); }
  bool undoTool(int toolId, QString* message) {
    return m_agent->undoTool(toolId, message);
  }
  bool isStreaming() const { return m_streaming; }
  bool isToolRunning() const { return m_agent && m_agent->isToolRunning(); }
  int queueSize() const { return int(m_queue.size()); }
  const Conversation& conversation() const { return m_convo; }

 signals:
  void userAdded(int id, const QString& text, const QStringList& chips,
                 bool queued);
  void userDequeued(int id);
  void assistantStarted(int id);
  void assistantDelta(int id, const QString& delta);
  void assistantSetText(int id, const QString& text);
  void assistantStepFinished(int id, const QString& cleanedText);
  void assistantFinished(int id, bool aborted, bool error);
  void assistantError(int id, const QString& message);
  void toolAdded(int toolId, const QString& summary, const QString& detail,
                 bool confirmNeeded);
  void toolUpdated(int toolId, const ToolResult& result);
  void toolDecided(int toolId, const QString& status);
  void notice(const QString& text);
  void busyChanged(bool busy);
  void conversationLoaded();

 private slots:
  void onDelta(const QString& text);
  void onStepBoundary(const QString& cleanedText);
  void onAgentFinished(const QString& finalText, bool aborted, bool error,
                       const QString& errorMessage);
  void onToolAdded(int toolId, const QString& summary, const QString& detail,
                   bool confirmNeeded);
  void onToolUpdated(int toolId, const ToolResult& result);
  void onToolDecided(int toolId, const QString& status);

 private:
  struct Item {
    int id;
    QString display;
    QString content;
    QStringList chips;
    QStringList images;
  };
  void pump();
  void setBusy(bool busy);
  void resetForSwitch();
  void finishStream(bool aborted, bool error);

  ChatClient* m_client = nullptr;
  ChatStore* m_store = nullptr;
  const AppSettings* m_settings = nullptr;
  AgentTools* m_tools = nullptr;
  AgentRun* m_agent = nullptr;
  Conversation m_convo;
  QVector<Item> m_queue;
  bool m_streaming = false;
  bool m_busy = false;
  int m_nextId = 1;
  int m_currentId = -1;
  QString m_currentText;
  QSet<QString> m_discarded;
};
