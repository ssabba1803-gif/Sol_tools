#pragma once

#include <QHash>
#include <QScrollArea>
#include <QVector>

#include "agent/AgentTypes.h"
#include "core/CommandPlanner.h"

class QResizeEvent;

class AssistantBubble;
class QLabel;
class QPushButton;
class QVBoxLayout;
class RunCard;
class ToolCard;
class QWidget;
class TypingIndicator;

class ChatView : public QScrollArea {
  Q_OBJECT
 public:
  explicit ChatView(QWidget* parent = nullptr);

  int addUserMessage(const QString& text, const QStringList& chips,
                     bool queued);
  void clearQueuedChip(int id);
  void setUserFailed(int id);
  int addAssistantMessage();
  void appendAssistant(int id, const QString& delta);
  void finishAssistant(int id, bool aborted, bool error);
  void setAssistantError(int id, const QString& message);
  int addAssistantFilled(const QString& text);
  int addNotice(const QString& text);
  int addLogCard(const QString& title, const QString& text,
                 bool included = true);
  int addConfirmCard(const CommandPlan& plan);
  int addRunCard(const QString& title, const QString& subtitle);
  void appendRunOutput(int id, const QString& chunk);
  void finishRun(int id, int exitCode, bool aborted);
  int addToolCard(int toolId, const QString& summary, const QString& detail,
                  bool confirmNeeded);
  void updateToolCard(int viewId, const ToolResult& result);
  void decideToolCard(int viewId, const QString& status);
  void undoMarkToolCard(int viewId, const QString& message);
  void setAssistantText(int id, const QString& text);
  void finishAssistantStep(int id, const QString& cleanedText);
  void showTypingStatus(const QString& text);
  void clearAll();
  void scrollToBottom();
  void setFontPx(int px);
  int fontPx() const { return m_fontPx; }

 signals:
  void zoomChanged(int px);

 protected:
  void resizeEvent(QResizeEvent* e) override;
  void wheelEvent(QWheelEvent* e) override;

 signals:
  void runRequested(const CommandPlan& plan);
  void stopRequested();
  void retryRequested(int viewId);
  void toolRunClicked(int toolId);
  void toolCancelClicked(int toolId);
  void toolUndoClicked(int toolId);

 private:
  QWidget* wrapRow(QWidget* child, int rightMargin);
  QWidget* wrapWide(QWidget* child);
  void updateWideWidths();
  void insertWidget(QWidget* w);
  void applyStatusState(QPushButton* s, const char* state,
                        const QString& text);
  QWidget* m_canvas = nullptr;
  QVBoxLayout* m_layout = nullptr;
  QHash<int, AssistantBubble*> m_asst;
  QHash<int, QPushButton*> m_chips;
  QHash<int, RunCard*> m_runs;
  QHash<int, ToolCard*> m_tools;
  QVector<QWidget*> m_wide;
  int m_fontPx = 13;
  TypingIndicator* m_typing = nullptr;
  QWidget* m_typingRow = nullptr;
  QWidget* m_lastAsstRow = nullptr;
  AssistantBubble* m_lastAsst = nullptr;
  int m_nextId = 1;
};
