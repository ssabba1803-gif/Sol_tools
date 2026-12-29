#pragma once

#include <QFrame>
#include <QString>

class QLabel;
class QTimer;

// Small left bubble with softly animated "•••" dots + short status text,
// shown under the user's message until the answer body starts streaming.
class TypingIndicator : public QFrame {
  Q_OBJECT
 public:
  explicit TypingIndicator(QWidget* parent = nullptr);
  void setStatusText(const QString& text);

 private slots:
  void onTick();

 private:
  void paintLabel();
  QLabel* m_label = nullptr;
  QTimer* m_timer = nullptr;
  QString m_text;
  int m_phase = 0;
};
