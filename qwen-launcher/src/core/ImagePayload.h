#pragma once

#include <QByteArray>
#include <QJsonValue>
#include <QString>
#include <QStringList>

// Clipboard image attachments: PNG data URLs for OpenAI-compatible
// multimodal content. Text-only messages keep a plain string content so
// text-only servers stay 100% compatible.
namespace imagex {

constexpr int kMaxImages = 4;
constexpr int kMaxSide = 1600;                  // longest edge after resize
constexpr qint64 kMaxSourceFileBytes = 20LL * 1024 * 1024;  // file cap
constexpr qint64 kMaxEncodedBytes = 3LL * 1024 * 1024;  // PNG per image

QString dataUrl(const QByteArray& png);  // data:image/png;base64,...
QString chipLabel(int index, qint64 bytes);
QString fileChipLabel(const QString& name, qint64 bytes);

// Content value for one user message: the plain text when images is empty,
// otherwise an array of {"type":"text"} + {"type":"image_url"} parts.
// Only data:image/* URLs are accepted and at most kMaxImages are kept.
QJsonValue userContent(const QString& text, const QStringList& images);

// Pending-attachment marker stored in PendingContext::text for image chips.
QString pendingMarker(const QString& url);
bool isImagePending(const QString& text, QString* url);

}  // namespace imagex
