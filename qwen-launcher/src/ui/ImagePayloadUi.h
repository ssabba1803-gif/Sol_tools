#pragma once

#include <QByteArray>
#include <QIcon>
#include <QImage>
#include <QString>

// Widgets-side helpers for clipboard/file image attachments.
namespace imagex {

// Encodes an image as PNG bytes (empty when img is null or saving fails).
QByteArray encodePng(const QImage& img);

// Loads an image file with size, dimension and decompression-bomb guards;
// returns a null QImage when the file is missing, too big or corrupt.
QImage loadImageFile(const QString& path);

// Scales to <= kMaxSide and re-encodes until the PNG fits kMaxEncodedBytes;
// empty when the image still exceeds the cap after downscaling.
QByteArray encodeForChat(const QImage& img);

// 28px thumbnail for an image pending attachment; null icon otherwise.
QIcon chipIcon(const QString& pendingText);

}  // namespace imagex
