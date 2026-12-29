#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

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

// Extra facts gathered while decoding (lossy decode, mixed line endings).
struct TextMeta {
    bool decodeError = false;   // replacement chars / decoder error
    bool mixedNewlines = false; // CRLF and LF lines both present
    QVector<bool> lineEndings;  // true = CRLF per newline, empty if uniform
};

bool isBinaryExtension(const QString& path);
QString binaryExtensionLabel(const QString& path);
RawFile readBytes(const QString& path, const CancelFlag& cancel);
// Decodes UTF-8 / UTF-8 BOM / UTF-16 BOM / CP949 / Latin-1 fallback.
// Line endings are normalized to '\n'; *encoding receives the detected form
// so saving writes the original encoding back. *meta (optional) reports
// lossy decoding and per-line endings for mixed-newline files.
QString decodeText(const QByteArray& data, TextEncoding* encoding,
                   TextMeta* meta = nullptr);
QByteArray encodeText(const QString& text, bool crlf, TextEncoding encoding,
                      const QVector<bool>* lineEndings = nullptr,
                      bool* lossy = nullptr);
// True when every character of text can be stored in the encoding without
// replacement or silent fallback; *detail explains the loss otherwise.
bool textEncodesLosslessly(const QString& text, bool crlf,
                           TextEncoding encoding, QString* detail);
bool writeTextFile(const QString& path, const QString& text, bool crlf,
                   TextEncoding encoding, QString* error,
                   const QVector<bool>* lineEndings = nullptr);
QString encodingName(TextEncoding encoding);
