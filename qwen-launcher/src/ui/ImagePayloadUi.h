#pragma once

#include <QByteArray>
#include <QIcon>
#include <QImage>
#include <QString>

// Widgets-side helpers for clipboard/file image attachments.
namespace imagex {

// Encodes an image as PNG bytes (empty when img is null or saving fails).
QByteArray encodePng(const QImage& img);

// 28px thumbnail for an image pending attachment; null icon otherwise.
QIcon chipIcon(const QString& pendingText);

}  // namespace imagex
