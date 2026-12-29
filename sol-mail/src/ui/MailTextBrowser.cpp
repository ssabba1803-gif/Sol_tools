#include "ui/MailTextBrowser.h"

#include <QDesktopServices>
#include <QImageReader>
#include <QTextDocument>
#include <QWheelEvent>

namespace {

QVariant imageFromFile(const QString& path) {
  if (path.isEmpty()) {
    return QVariant();
  }
  const QImage img = QImageReader(path).read();
  return img.isNull() ? QVariant() : QVariant(img);
}

}  // namespace

MailTextBrowser::MailTextBrowser(QWidget* parent) : QTextBrowser(parent) {
  setObjectName(QStringLiteral("previewBrowser"));
  setOpenExternalLinks(false);
  setOpenLinks(false);
  setFrameShape(QFrame::NoFrame);
  setProperty("light", false);
  connect(this, &QTextBrowser::anchorClicked, this,
          &MailTextBrowser::onAnchorClicked);
}

bool MailTextBrowser::allowedExternal(const QUrl& url) {
  const QString scheme = url.scheme().toLower();
  return scheme == QStringLiteral("http") ||
         scheme == QStringLiteral("https") ||
         scheme == QStringLiteral("mailto");
}

void MailTextBrowser::onAnchorClicked(const QUrl& url) {
  if (!allowedExternal(url)) {
    return;
  }
  QDesktopServices::openUrl(url);
}

void MailTextBrowser::setCidFiles(const QHash<QString, QString>& files) {
  m_cid = files;
}

void MailTextBrowser::setRemoteImages(
    const QHash<QString, QImage>& images) {
  m_remote = images;
}

void MailTextBrowser::clearContent() {
  clear();
  m_cid.clear();
}

void MailTextBrowser::resetZoom() {
  while (m_zoom < 0) {
    zoomIn(1);
    ++m_zoom;
  }
  while (m_zoom > 0) {
    zoomOut(1);
    --m_zoom;
  }
}

QVariant MailTextBrowser::loadResource(int type, const QUrl& name) {
  if (type != QTextDocument::ImageResource) {
    return QTextBrowser::loadResource(type, name);
  }
  const QString scheme = name.scheme().toLower();
  if (scheme == QStringLiteral("cid")) {
    return imageFromFile(m_cid.value(name.path()));
  }
  if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https")) {
    const QString key = name.toString();
    return m_remote.contains(key) ? QVariant(m_remote.value(key))
                                  : QVariant();
  }
  return QTextBrowser::loadResource(type, name);
}

void MailTextBrowser::wheelEvent(QWheelEvent* e) {
  if (!e->modifiers().testFlag(Qt::ControlModifier)) {
    QTextBrowser::wheelEvent(e);
    return;
  }
  const int delta = e->angleDelta().y() > 0 ? 1 : -1;
  if (delta > 0 && m_zoom < 8) {
    zoomIn(1);
    ++m_zoom;
  }
  if (delta < 0 && m_zoom > -4) {
    zoomOut(1);
    --m_zoom;
  }
  e->accept();
}
