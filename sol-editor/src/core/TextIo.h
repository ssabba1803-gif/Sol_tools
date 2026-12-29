#pragma once

#include <QByteArray>
#include <QString>

#include "CancelFlag.h"

enum class TextEncoding { Utf8, Utf8Bom, Utf16LE, Utf16BE, Cp949, Latin1 };

inline constexpr qint64 kMaxFileBytes = 32 * 1024 * 1024;

struct RawFile {
    QByteArray data;
    bool crlf = false;
    bool ok = false;
    bool canceled = false;
    bool binary = false;
    qint64 bytes = 0;
    QString error;
};

bool isBinaryExtension(const QString& path);
QString binaryExtensionLabel(const QString& path);
RawFile readBytes(const QString& path, const CancelFlag& cancel);
// Decodes UTF-8 / UTF-8 BOM / UTF-16 BOM / CP949 / Latin-1 fallback.
// Line endings are normalized to '\n'; *encoding receives the detected form
// so saving writes the original encoding back.
QString decodeText(const QByteArray& data, TextEncoding* encoding);
QByteArray encodeText(const QString& text, bool crlf, TextEncoding encoding);
bool writeTextFile(const QString& path, const QString& text, bool crlf,
                   TextEncoding encoding, QString* error);
QString encodingName(TextEncoding encoding);
