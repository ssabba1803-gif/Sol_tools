#pragma once

#include <functional>
#include <QVector>
#include <QWidget>

#include "core/MailTypes.h"

class QHBoxLayout;
class QLabel;
class QPlainTextEdit;
class QPushButton;

// Inline attachment preview strip: image thumbnails, instant text viewer
// (.txt/.log/.v/.md ...) and one-click open for .pdf/.pptx/.xlsx.
// v1.4: "전체 저장" button saves every real attachment to the Downloads
// folder (inline cid: body images excluded, existing files never overwritten).
class AttachmentPanel : public QWidget {
  Q_OBJECT
 public:
  explicit AttachmentPanel(QWidget* parent = nullptr);
  // Inline cid: body images (signature / business card / screenshot) are not
  // listed; only real attachments show up.
  void setAttachments(const QVector<AttachmentRow>& atts, const QString& root,
                      const QString& bodyHtml = QString());
  void clearAttachments();
  int chipCount() const { return int(m_chips.size()); }
  QPushButton* chipAt(int i) const { return m_chips.value(i, nullptr); }
  QPushButton* chipForName(const QString& name) const;
  QLabel* titleLabel() const { return m_title; }
  QPlainTextEdit* viewer() const { return m_viewer; }
  QLabel* imageView() const { return m_image; }
  QPushButton* saveAllButton() const { return m_saveBtn; }
  QLabel* noticeLabel() const { return m_notice; }
  QPushButton* openFolderButton() const { return m_openBtn; }
  // Tests point this at a temp folder; empty = QStandardPaths DownloadLocation.
  void setDownloadDir(const QString& dir) { m_downloadDir = dir; }
  // Confirmation for doc/xls/ppt/zip before the OS opens them.
  using ConfirmHook = std::function<bool(const QString&, const QString&)>;
  void setConfirmHook(ConfirmHook cb) { m_confirm = std::move(cb); }

 signals:
  void documentOpened(const QString& absPath);
  void savedAll(int saved, const QString& dir);

 private slots:
  void onChipClicked();
  void onSaveAllClicked();
  void onOpenFolderClicked();

 private:
  void showNotice(const QString& text, bool showFolder);
  void showTextFile(const QString& absPath);
  void showImageFile(const QString& absPath);
  void showMessage(const QString& msg);
  bool confirmOpen(const QString& name, const QString& text);
  QLabel* m_title = nullptr;
  QPushButton* m_saveBtn = nullptr;
  QLabel* m_notice = nullptr;
  QPushButton* m_openBtn = nullptr;
  QWidget* m_chipsHost = nullptr;
  QHBoxLayout* m_chipLayout = nullptr;
  QPlainTextEdit* m_viewer = nullptr;
  QLabel* m_image = nullptr;
  QVector<QPushButton*> m_chips;
  QVector<AttachmentRow> m_items;
  QString m_root;
  QString m_bodyHtml;
  QString m_downloadDir;
  QString m_lastDir;
  ConfirmHook m_confirm;
};
