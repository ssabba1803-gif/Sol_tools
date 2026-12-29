#include <QDir>
#include <QImage>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>

#include <memory>

#include "core/AppPaths.h"
#include "core/AttachmentStore.h"
#include "core/MailSource.h"
#include "core/MailSourceFactory.h"
#include "ui/MailListView.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"

void MainWindow::markMailRead(qint64 id) {
  if (!m_badgeIds.contains(id)) {
    return;
  }
  m_badgeIds.remove(id);
  if (m_badgeIds.isEmpty()) {
    clearBadge();
  }
}

void MainWindow::onMailSelected(qint64 id) {
  m_currentMailId = id;
  if (id <= 0) {
    m_preview->clearMail();
    return;
  }
  markMailRead(id);
  const MailDetail d = m_db.getMail(id);
  if (d.row.id <= 0) {
    m_preview->clearMail();
    return;
  }
  const QString root = apppaths::attachmentsDir();
  QHash<QString, QString> cidFiles;
  for (const AttachmentRow& a : d.attachments) {
    if (a.contentId.isEmpty() || a.relPath.isEmpty()) {
      continue;
    }
    cidFiles.insert(a.contentId, QDir(root).filePath(a.relPath));
  }
  m_preview->setMail(d, cidFiles, root);
}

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
  constexpr qint64 kMaxImageBytes = 10 * 1024 * 1024;
  const qint64 mailId = m_currentMailId;
  QNetworkRequest req{QUrl(url)};
  req.setTransferTimeout(0);
  req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                   QNetworkRequest::ManualRedirectPolicy);
  QNetworkReply* reply = m_nam->get(req);
  auto buf = std::make_shared<QByteArray>();
  auto tooBig = std::make_shared<bool>(false);
  connect(reply, &QNetworkReply::readyRead, this, [reply, buf, tooBig]() {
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
}

void MainWindow::onOpenInOutlook() {
  if (m_currentMailId <= 0) {
    return;
  }
  const MailDetail d = m_db.getMail(m_currentMailId);
  if (d.row.id <= 0) {
    return;
  }
  std::unique_ptr<IMailSource> src =
      createMailSource(m_settings, m_creds.get());
  QString err;
  if (!src->openInOutlook(d.row, &err)) {
    QMessageBox::information(this, QStringLiteral("Outlook에서 열기"), err);
  }
}
