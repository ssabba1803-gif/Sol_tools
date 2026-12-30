#include "core/ImagePayload.h"

#include <QJsonArray>
#include <QJsonObject>

namespace imagex {

namespace {

const char kMarker[] = "\x01image:";

QString sizeText(qint64 bytes) {
    if (bytes < 1024) {
        return QStringLiteral("%1 B").arg(bytes);
    }
    return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
}

}  // namespace

QString dataUrl(const QByteArray& png) {
    return QStringLiteral("data:image/png;base64,") +
           QString::fromLatin1(png.toBase64());
}

QString chipLabel(int index, qint64 bytes) {
    return QStringLiteral("🖼 이미지 %1 (%2)")
        .arg(index)
        .arg(sizeText(bytes));
}

QString fileChipLabel(const QString& name, qint64 bytes) {
    return QStringLiteral("🖼 %1 (%2)").arg(name, sizeText(bytes));
}

QJsonValue userContent(const QString& text, const QStringList& images) {
    QStringList valid;
    for (const QString& url : images) {
        if (valid.size() >= kMaxImages) {
            break;
        }
        if (url.startsWith(QStringLiteral("data:image/"))) {
            valid.append(url);
        }
    }
    if (valid.isEmpty()) {
        return QJsonValue(text);
    }
    QJsonObject textPart;
    textPart.insert(QStringLiteral("type"), QStringLiteral("text"));
    textPart.insert(QStringLiteral("text"), text);
    QJsonArray parts;
    parts.append(textPart);
    for (const QString& url : valid) {
        QJsonObject imageUrl;
        imageUrl.insert(QStringLiteral("url"), url);
        QJsonObject part;
        part.insert(QStringLiteral("type"), QStringLiteral("image_url"));
        part.insert(QStringLiteral("image_url"), imageUrl);
        parts.append(part);
    }
    return QJsonValue(parts);
}

QString pendingMarker(const QString& url) {
    return QString::fromLatin1(kMarker) + url;
}

bool isImagePending(const QString& text, QString* url) {
    const QString prefix = QString::fromLatin1(kMarker);
    if (!text.startsWith(prefix)) {
        return false;
    }
    if (url) {
        *url = text.mid(prefix.size());
    }
    return true;
}

}  // namespace imagex
