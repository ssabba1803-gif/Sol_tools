#pragma once

#include <QByteArray>
#include <QString>

namespace textx {

// Decode file/log bytes: UTF-8 first, CP949 fallback (Korean Windows logs).
QString decodeBytes(const QByteArray& data);

// True when bytes are valid UTF-8.
bool isValidUtf8(const QByteArray& data);

// True for binary data: NUL bytes or a high share of control bytes
// (UTF-16 text with a BOM is treated as text).
bool looksBinary(const QByteArray& data);

}  // namespace textx
