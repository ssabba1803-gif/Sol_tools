#pragma once

#include <QFrame>
#include <QStringList>

class QHBoxLayout;
class QToolButton;
class QWidget;
class InputEdit;

class InputBar : public QFrame {
  Q_OBJECT
 public:
  explicit InputBar(QWidget* parent = nullptr);

  void setBusy(bool busy);
  void setAttachmentLabels(const QStringList& labels);
  void clear();
  QString text() const;
  void focusInput();

 signals:
  void sendRequested(const QString& text);
  void stopRequested();
  void attachClicked();
  void filesDropped(const QStringList& paths);
  void attachmentRemoved(int index);

 private slots:
  void onSendClicked();
  void requestSend();
  void adjustHeight();
  void refreshButton();

 private:
  InputEdit* m_edit = nullptr;
  QToolButton* m_plus = nullptr;
  QToolButton* m_send = nullptr;
  QWidget* m_chipRow = nullptr;
  QHBoxLayout* m_chipLay = nullptr;
  bool m_busy = false;
};
