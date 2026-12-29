#pragma once

#include <QFrame>

class QLabel;
class QPlainTextEdit;

class RunCard : public QFrame {
  Q_OBJECT
 public:
  RunCard(const QString& title, const QString& subtitle,
          QWidget* parent = nullptr);
  void appendOutput(const QString& chunk);
  void finish(int exitCode, bool aborted);
  QString output() const { return m_text; }

 private:
  QLabel* m_status = nullptr;
  QPlainTextEdit* m_log = nullptr;
  QString m_text;
};
