#pragma once

#include <QHash>
#include <QImage>
#include <QTextBrowser>
#include <QUrl>

// Rich text preview engine (no browser engine). Resolves inline cid:
// images from local attachment files and user-approved remote images.
class MailTextBrowser : public QTextBrowser {
  Q_OBJECT
 public:
  explicit MailTextBrowser(QWidget* parent = nullptr);
  void setCidFiles(const QHash<QString, QString>& files);
  void setRemoteImages(const QHash<QString, QImage>& images);
  void clearContent();
  void resetZoom();
  int zoomLevel() const { return m_zoom; }
  static bool allowedExternal(const QUrl& url);

 protected:
  QVariant loadResource(int type, const QUrl& name) override;
  void wheelEvent(QWheelEvent* e) override;

 private slots:
  void onAnchorClicked(const QUrl& url);

 private:
  QHash<QString, QString> m_cid;
  QHash<QString, QImage> m_remote;
  int m_zoom = 0;
};
