#pragma once

#include <QFrame>
#include <QPoint>

class QLabel;
class QToolButton;

// Floating overlay header (no full-width bar). Top-left pill: + / ⚙
// (+ small offline badge only when not connected). Top-right pill:
// window buttons. Empty space drags the frameless window.
class TitleBar : public QFrame {
  Q_OBJECT
 public:
  enum ConnState { Offline = 0, Connected = 1, Failed = 2 };

  explicit TitleBar(QWidget* parent = nullptr);
  void setConnectionState(int state);
  void setModel(const QString& modelId);

 signals:
  void newChatClicked();
  void settingsToggled(bool on);
  void minimizeClicked();
  void maximizeClicked();
  void closeClicked();

 protected:
  void mousePressEvent(QMouseEvent* e) override;
  void mouseMoveEvent(QMouseEvent* e) override;
  void mouseDoubleClickEvent(QMouseEvent* e) override;

 private:
  QLabel* m_status = nullptr;
  QLabel* m_hint = nullptr;
  QToolButton* m_gear = nullptr;
  QPoint m_dragOffset;
  QString m_modelId;
  int m_connState = Offline;
};
