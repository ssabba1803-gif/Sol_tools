#include "ui/MailTextBrowser.h"

#include <QBuffer>
#include <QDesktopServices>
#include <QImageReader>
#include <QTextDocument>
#include <QWheelEvent>

namespace {

// 1x1 transparent pixel: every denied resource returns a valid value (never
// an invalid QVariant) so QTextDocument cannot fall back to local/UNC files.
QVariant deniedImage() {
  static const QImage px = [] {
    QImage img(1, 1, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    return img;
  }();
  return QVariant(px);
}
QVariant imageFromFile(const QString& path) {
  if (path.isEmpty()) {
    return deniedImage();
  }
  const QImage img = QImageReader(path).read();
  return img.isNull() ? deniedImage() : QVariant(img);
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

namespace {

// data:image/...;base64,... -> QImage (capped, never touches local files).
QVariant imageFromDataUrl(const QUrl& url) {
  const QString s = url.toString();
  const int comma = int(s.indexOf(QLatin1Char(',')));
  if (comma < 0) {
    return deniedImage();
  }
  const QString head = s.left(comma).toLower();
  if (!head.startsWith(QStringLiteral("data:image/"))) {
    return deniedImage();
  }
  const QByteArray body = s.mid(comma + 1).toUtf8();
  if (body.size() > 8 * 1024 * 1024) {
    return deniedImage();
  }
  const QByteArray bytes = head.contains(QStringLiteral(";base64"))
      ? QByteArray::fromBase64(body)
      : QByteArray::fromPercentEncoding(body);
  QImage img;
  if (!img.loadFromData(bytes)) {
    return deniedImage();
  }
  return QVariant(img);
}

}  // namespace

QVariant MailTextBrowser::loadResource(int type, const QUrl& name) {
  // Default-deny: only cid (inline attachment map), approved http(s) images
  // from m_remote, and data:image resolve. Everything else returns a valid
  // safe value (1x1 transparent image for images) because an invalid
  // QVariant would make QTextDocument read local/UNC files by itself.
  if (type == QTextDocument::StyleSheetResource ||
      type == QTextDocument::HtmlResource) {
    return QVariant(QString());
  }
  if (type != QTextDocument::ImageResource) {
    return QVariant(QByteArray());
  }
  const QString scheme = name.scheme().toLower();
  if (scheme == QStringLiteral("cid")) {
    return imageFromFile(m_cid.value(name.path()));
  }
  if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https")) {
    const QString key = name.toString();
    return m_remote.contains(key) ? QVariant(m_remote.value(key))
                                  : deniedImage();
  }
  if (scheme == QStringLiteral("data")) {
    return imageFromDataUrl(name);
  }
  return deniedImage();
}

void MailTextBrowser::wheelEvent(QWheelEvent* e) {
  if (!e->modifiers().testFlag(Qt::ControlModifier)) {
    QTextBrowser::wheelEvent(e);
    return;
  }
  const int delta = e->angleDelta().y() > 0 ? 1 : -1;
  if (delta > 0 && m_zoom < 8) { zoomIn(1); ++m_zoom; }
  if (delta < 0 && m_zoom > -4) { zoomOut(1); --m_zoom; }
  e->accept();
}
