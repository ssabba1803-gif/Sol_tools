#pragma once

#include <QFrame>

#include "agent/AgentTypes.h"

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QToolButton;

// Collapsible one-line tool card: title + status; expands to show the
// command/diff preview and execution log. Confirm mode shows Run/Cancel.
class ToolCard : public QFrame {
  Q_OBJECT
 public:
  ToolCard(int toolId, const QString& summary, const QString& detail,
           bool confirmNeeded, QWidget* parent = nullptr);

  void setRunning();
  void setResult(const ToolResult& result);
  void setDecided(const QString& status);
  void setUndone(const QString& message);
  int toolId() const { return m_toolId; }
  bool isExpanded() const { return m_expanded; }

 signals:
  void runClicked(int toolId);
  void cancelClicked(int toolId);
  void undoClicked(int toolId);

 private slots:
  void toggleBody();
  void onRun();
  void onCancel();
  void onUndo();

 private:
  void setExpanded(bool on);

  int m_toolId;
  QString m_detail;
  QToolButton* m_toggle = nullptr;
  QLabel* m_status = nullptr;
  QPlainTextEdit* m_log = nullptr;
  QLabel* m_files = nullptr;
  QPushButton* m_run = nullptr;
  QPushButton* m_cancel = nullptr;
  QPushButton* m_undo = nullptr;
  bool m_expanded = false;
  bool m_waiting = false;
};
