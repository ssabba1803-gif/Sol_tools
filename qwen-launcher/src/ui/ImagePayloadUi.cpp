#include "ui/ImagePayloadUi.h"

#include <QBuffer>
#include <QPixmap>

#include "core/ImagePayload.h"

namespace imagex {

QByteArray encodePng(const QImage& img) {
    QByteArray bytes;
    if (img.isNull()) {
        return bytes;
    }
    QBuffer buf(&bytes);
    if (!buf.open(QIODevice::WriteOnly)) {
        return QByteArray();
    }
    img.save(&buf, "PNG");
    return bytes;
}

QIcon chipIcon(const QString& pendingText) {
    QString url;
    if (!isImagePending(pendingText, &url)) {
        return QIcon();
    }
    const int comma = int(url.indexOf(QLatin1Char(',')));
    if (comma < 0) {
        return QIcon();
    }
    const QImage img =
        QImage::fromData(QByteArray::fromBase64(url.mid(comma + 1).toLatin1()));
    if (img.isNull()) {
        return QIcon();
    }
    return QIcon(QPixmap::fromImage(
        img.scaled(28, 28, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
}

}  // namespace imagex
