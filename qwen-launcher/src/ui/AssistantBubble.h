#pragma once

#include <QElapsedTimer>
#include <QFrame>
#include <QString>

class QLabel;
class QTimer;
class QToolButton;
class QVBoxLayout;

class AssistantBubble : public QFrame {
  Q_OBJECT
 public:
  explicit AssistantBubble(QWidget* parent = nullptr);

  void setThinking(bool on);
  void setZoomPx(int bodyPx);
  void appendText(const QString& delta);
  void setFullText(const QString& text);
  void finalize(bool aborted, bool error);
  bool isFinished() const { return !m_streaming; }
  QString text() const { return m_text; }
  QLabel* lastTextLabel() const { return m_lastLabel; }
  int blockCount() const { return m_renderedBlocks; }

 signals:
  void stopClicked();

 private slots:
  void onTick();

 private:
  void rebuild();
  void updateIncremental();
  void updateFooter();
  QVBoxLayout* m_body = nullptr;
  QLabel* m_footer = nullptr;
  QLabel* m_lastLabel = nullptr;
  QToolButton* m_stop = nullptr;
  QTimer* m_tick = nullptr;
  QElapsedTimer m_timer;
  QElapsedTimer m_lastRebuild;
  QString m_text;
  int m_codePx = 12;
  int m_renderedBlocks = 0;
  bool m_streaming = true;
  bool m_aborted = false;
  bool m_error = false;
  bool m_dirty = false;
  bool m_thinking = false;
};
