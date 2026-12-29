#pragma once

#include <QByteArray>
#include <QString>

namespace eml {

QString decodeCharset(const QByteArray& bytes, const QString& charset);
QByteArray decodeQuotedPrintable(const QByteArray& in);
QByteArray decodeTransfer(const QByteArray& body, const QString& cte);
QByteArray wrapBase64(const QByteArray& data, int cols = 76);
qint64 parseRfc2822(const QString& date);
QByteArray percentDecodeBytes(const QByteArray& in);
QString percentDecode(const QByteArray& in);

}  // namespace eml
