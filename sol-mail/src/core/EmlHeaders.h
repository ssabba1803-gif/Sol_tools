#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>

namespace eml {

struct Header {
  QString key;
  QString value;
};

struct ContentType {
  QString type;
  QString subtype;
  QHash<QString, QString> params;
  QString charset() const { return params.value(QStringLiteral("charset")); }
  bool isMultipart() const { return type == QStringLiteral("multipart"); }
};

struct Disposition {
  QString type;
  QString filename;
};

bool splitHeaderBody(const QByteArray& raw, QByteArray* headerBlock,
                     QByteArray* body);
QList<Header> parseHeaders(const QByteArray& headerBlock);
QString headerValue(const QList<Header>& headers, const QString& key);
QString decodeRfc2047(const QString& input);
ContentType parseContentType(const QString& value);
Disposition parseDisposition(const QString& value);
QString decodeRfc2231(const QByteArray& rawValue);

}  // namespace eml
