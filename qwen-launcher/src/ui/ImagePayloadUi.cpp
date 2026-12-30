#include "ui/ImagePayloadUi.h"

#include <QBuffer>
#include <QFileInfo>
#include <QImageReader>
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

QImage loadImageFile(const QString& path) {
    const QFileInfo fi(path);
    if (!fi.exists() || fi.size() <= 0 || fi.size() > kMaxSourceFileBytes) {
        return QImage();
    }
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize sz = reader.size();
    if (!sz.isValid() || sz.width() <= 0 || sz.height() <= 0) {
        return QImage();
    }
    if (qint64(sz.width()) * qint64(sz.height()) > 64LL * 1000 * 1000) {
        return QImage();
    }
    return reader.read();
}

QByteArray encodeForChat(const QImage& img) {
    if (img.isNull()) {
        return QByteArray();
    }
    QImage base = img;
    if (base.width() > kMaxSide || base.height() > kMaxSide) {
        base = base.scaled(kMaxSide, kMaxSide, Qt::KeepAspectRatio,
                           Qt::SmoothTransformation);
    }
    QByteArray png = encodePng(base);
    int side = kMaxSide;
    while (!png.isEmpty() && png.size() > kMaxEncodedBytes && side > 400) {
        side = side * 3 / 4;
        const QImage smaller = base.scaled(side, side, Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation);
        png = encodePng(smaller);
    }
    if (png.size() > kMaxEncodedBytes) {
        return QByteArray();
    }
    return png;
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
