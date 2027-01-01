#pragma once

#include <QFrame>
#include <QStringList>
#include <QVector>

#include "core/AiChatAction.h"

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

// v1.5 right-side AI chat drawer: context-aware questions about the selected
// mail / current list, plus allowlisted commands that run only after the user
// presses [실행] on the confirmation card. Read-only mail client: no send.
class AiChatDrawer : public QFrame {
  Q_OBJECT
 public:
  explicit AiChatDrawer(QWidget* parent = nullptr);
  void setAiAvailable(bool available);
  bool aiAvailable() const { return m_aiAvailable; }
  void setModelInfo(const QString& modelId, const QString& baseUrl);
  void setTargetState(const QString& target, bool flagged, bool read,
                      const QVector<qint64>& ids = {});
  void setContextBrief(const QString& text);
  void setBusy(bool busy);
  bool busy() const { return m_busy; }
  void showGreeting();
  void appendUser(const QString& text);
  void appendAi(const QString& text, int ms = -1);
  void appendSystem(const QString& text);
  void presentReply(const QString& content, int ms);
  void presentAction(const AiChatAction& action);
  void finishAction(const QString& message);
  QString historyText() const;
  AiChatAction pendingAction() const { return m_action; }
  bool hasPendingAction() const { return m_action.valid && m_action.allowed; }
  QPlainTextEdit* log() const { return m_log; }
  QLineEdit* input() const { return m_input; }
  QPushButton* sendButton() const { return m_send; }
  QPushButton* runButton() const { return m_runBtn; }
  QPushButton* cancelButton() const { return m_cancelBtn; }
  QPushButton* copyButton() const { return m_copy; }
  QLabel* contextLabel() const { return m_context; }
  QLabel* modelInfoLabel() const { return m_modelInfo; }
  QLabel* actionLabel() const { return m_actionText; }
  QFrame* actionCard() const { return m_card; }

 signals:
  void questionAsked(const QString& question);
  void actionConfirmed(const AiChatAction& action);
  void actionCanceled(const QString& name);
  void closeRequested();

 private slots:
  void onSend();
  void onRun();
  void onCancel();
  void onCopy();

 private:
  void buildUi();
  void buildActionCard(QVBoxLayout* v);
  void hideCard();
  void captureAskTarget();
  QString cardTarget(const QString& name, const QString& arg) const;
  QString cardChange(const QString& name, const QString& arg) const;
  // Mail target at the moment the question was sent: the reply may arrive
  // after the list selection moved, and the card must keep describing and
  // acting on the mail(s) the question was about.
  struct AskTarget {
    QString target;
    QVector<qint64> ids;
    bool flagged = false;
    bool read = false;
    bool valid = false;
  };
  QLabel* m_context = nullptr;
  QLabel* m_modelInfo = nullptr;
  QPlainTextEdit* m_log = nullptr;
  QLineEdit* m_input = nullptr;
  QPushButton* m_send = nullptr;
  QPushButton* m_copy = nullptr;
  QFrame* m_card = nullptr;
  QLabel* m_actionText = nullptr;
  QLabel* m_actionHint = nullptr;
  QPushButton* m_runBtn = nullptr;
  QPushButton* m_cancelBtn = nullptr;
  bool m_aiAvailable = false;
  bool m_busy = false;
  bool m_greeted = false;
  AiChatAction m_action;
  QString m_lastReply;
  QStringList m_history;
  QString m_contextBrief;
  QString m_target;
  QVector<qint64> m_targetIds;
  bool m_targetFlagged = false;
  bool m_targetRead = false;
  AskTarget m_ask;
};
