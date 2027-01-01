#pragma once

#include <QHash>
#include <QImage>
#include <QStringList>
#include <QWidget>

#include "core/MailTypes.h"

class AttachmentPanel;
class MailTextBrowser;
class QFrame;
class QLabel;
class QPushButton;

class MailPreview : public QWidget {
  Q_OBJECT
 public:
  explicit MailPreview(QWidget* parent = nullptr);
  void setMail(const MailDetail& detail,
               const QHash<QString, QString>& cidFiles,
               const QString& attachmentsRoot);
  void clearMail();
  void setDarkMode(bool dark);
  bool darkMode() const { return m_dark; }
  void setFlagged(bool flagged);
  bool flagged() const { return m_detail.row.flagged; }
  void setRemoteImages(const QHash<QString, QImage>& images);
  void allowExternalImages();
  int blockedExternalCount() const { return m_blockedCount; }
  const MailDetail& detail() const { return m_detail; }
  MailTextBrowser* browser() const { return m_browser; }
  AttachmentPanel* attachmentPanel() const { return m_attach; }
  QPushButton* modeButton() const { return m_modeBtn; }
  QPushButton* imageButton() const { return m_imageBtn; }
  QPushButton* flagButton() const { return m_flagBtn; }

 signals:
  void showImagesRequested(const QStringList& urls);
  void modeToggled(bool dark);
  void flagToggleRequested(qint64 id, bool flag);
  void attachmentsSaved(int saved, const QString& dir);

 private slots:
  void onModeClicked();
  void onImageClicked();
  void onFlagClicked();

 private:
  void render();
  void updateModeUi();
  void updateFlagUi();
  MailDetail m_detail;
  QHash<QString, QString> m_cidFiles;
  QHash<QString, QImage> m_remote;
  bool m_dark = true;
  bool m_allowExternal = false;
  int m_blockedCount = 0;
  QStringList m_blockedUrls;
  QWidget* m_header = nullptr;
  QLabel* m_prio = nullptr;
  QLabel* m_tag = nullptr;
  QLabel* m_subject = nullptr;
  QLabel* m_meta = nullptr;
  QLabel* m_to = nullptr;
  QFrame* m_summaryBox = nullptr;
  QLabel* m_summary = nullptr;
  QPushButton* m_modeBtn = nullptr;
  QPushButton* m_imageBtn = nullptr;
  QPushButton* m_flagBtn = nullptr;
  MailTextBrowser* m_browser = nullptr;
  AttachmentPanel* m_attach = nullptr;
};
