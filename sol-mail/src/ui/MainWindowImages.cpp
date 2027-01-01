#include <QHostInfo>
#include <QImage>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>

#include <memory>

#include "core/RemoteImagePolicy.h"
#include "ui/MailPopupWindow.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"

void MainWindow::onShowImages(const QStringList& urls) {
  m_remoteImages.clear();
  QStringList unique;
  for (const QString& u : urls) {
    if (!unique.contains(u)) {
      unique.append(u);
    }
  }
  if (unique.isEmpty()) {
    return;
  }
  m_pendingImageCount = int(unique.size());
  for (const QString& u : unique) {
    fetchRemoteImage(u);
  }
}

void MainWindow::fetchRemoteImage(const QString& url) {
  const qint64 mailId = m_currentMailId;
  auto start = [this, url, mailId]() {
    constexpr qint64 kMaxImageBytes = 10 * 1024 * 1024;
    QNetworkRequest req{QUrl(url)};
    req.setTransferTimeout(0);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::ManualRedirectPolicy);
    QNetworkReply* reply = m_nam->get(req);
    auto buf = std::make_shared<QByteArray>();
    auto tooBig = std::make_shared<bool>(false);
    connect(reply, &QNetworkReply::readyRead, this,
            [reply, buf, tooBig]() {
      buf->append(reply->readAll());
      if (buf->size() > kMaxImageBytes) {
        *tooBig = true;
        reply->abort();
      }
    });
    QTimer::singleShot(6000, reply, [reply]() { reply->abort(); });
    connect(reply, &QNetworkReply::finished, this,
            [this, reply, url, mailId, buf, tooBig]() {
      const int status =
          reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
      QByteArray data = *buf;
      data.append(reply->readAll());
      const bool ok = reply->error() == QNetworkReply::NoError &&
                      status >= 200 && status < 300 && !*tooBig &&
                      data.size() <= kMaxImageBytes;
      reply->deleteLater();
      if (mailId != m_currentMailId) {
        return;
      }
      if (!ok) {
        onRemoteImageDone(url);
        return;
      }
      const QImage img = QImage::fromData(data);
      if (!img.isNull()) {
        m_remoteImages.insert(url, img);
      }
      onRemoteImageDone(url);
    });
  };
  // Loopback / private destinations are refused before any request is made,
  // both for literal IPs and for host names that resolve to them.
  const QUrl u(url);
  if (!remimg::isAllowedUrl(u)) {
    onRemoteImageDone(url);
    return;
  }
  QHostAddress literal;
  if (literal.setAddress(u.host())) {
    start();
    return;
  }
  QHostInfo::lookupHost(u.host(), this,
                        [this, url, start](const QHostInfo& info) {
    if (remimg::anyBlockedAddress(info.addresses())) {
      onRemoteImageDone(url);
      return;
    }
    start();
  });
}

void MainWindow::onRemoteImageDone(const QString& url) {
  Q_UNUSED(url);
  if (m_pendingImageCount > 0) {
    --m_pendingImageCount;
  }
  if (m_pendingImageCount > 0) {
    return;
  }
  m_preview->setRemoteImages(m_remoteImages);
  m_preview->allowExternalImages();
  if (m_popup && m_popup->isVisible()) {
    m_popup->preview()->setRemoteImages(m_remoteImages);
    m_popup->preview()->allowExternalImages();
  }
}
