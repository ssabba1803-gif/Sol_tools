#pragma once

#include <QHash>
#include <QImage>
#include <QStringList>
#include <QWidget>

#include "core/MailTypes.h"

class MailPreview;
class QLabel;
class QToolButton;
class WindowFrameNative;

// Separate mail window opened by double-clicking a row (like Outlook): the
// same dark preview (title / sender / recipients / date / attachments above
// the body / Ctrl+wheel zoom) in its own resizable frameless window.
class MailPopupWindow : public QWidget {
  Q_OBJECT
 public:
  explicit MailPopupWindow(QWidget* parent = nullptr);
  MailPreview* preview() const { return m_preview; }
  QLabel* titleLabel() const { return m_title; }
  void setMail(const MailDetail& detail,
               const QHash<QString, QString>& cidFiles,
               const QString& attachmentsRoot);

 signals:
  void showImagesRequested(const QStringList& urls);
  void closed(qint64 mailId);

 protected:
  void closeEvent(QCloseEvent* e) override;
  void keyPressEvent(QKeyEvent* e) override;
  bool eventFilter(QObject* obj, QEvent* e) override;

 private:
  QWidget* m_bar = nullptr;
  QLabel* m_title = nullptr;
  QToolButton* m_closeBtn = nullptr;
  MailPreview* m_preview = nullptr;
  WindowFrameNative* m_frame = nullptr;
  qint64 m_mailId = 0;
};
