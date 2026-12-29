#pragma once

#include <QVector>
#include <QWidget>

#include "core/MailTypes.h"

class QHBoxLayout;
class QLabel;
class QPlainTextEdit;
class QPushButton;

// Inline attachment preview strip: image thumbnails, instant text viewer
// (.txt/.log/.v/.md ...) and one-click open for .pdf/.pptx/.xlsx.
class AttachmentPanel : public QWidget {
  Q_OBJECT
 public:
  explicit AttachmentPanel(QWidget* parent = nullptr);
  void setAttachments(const QVector<AttachmentRow>& atts, const QString& root);
  void clearAttachments();
  int chipCount() const { return int(m_chips.size()); }
  QPushButton* chipAt(int i) const { return m_chips.value(i, nullptr); }
  QPushButton* chipForName(const QString& name) const;
  QLabel* titleLabel() const { return m_title; }
  QPlainTextEdit* viewer() const { return m_viewer; }
  QLabel* imageView() const { return m_image; }

 signals:
  void documentOpened(const QString& absPath);

 private slots:
  void onChipClicked();

 private:
  void showTextFile(const QString& absPath);
  void showImageFile(const QString& absPath);
  void showMessage(const QString& msg);
  QLabel* m_title = nullptr;
  QWidget* m_chipsHost = nullptr;
  QHBoxLayout* m_chipLayout = nullptr;
  QPlainTextEdit* m_viewer = nullptr;
  QLabel* m_image = nullptr;
  QVector<QPushButton*> m_chips;
  QVector<AttachmentRow> m_items;
  QString m_root;
};
