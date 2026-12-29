#pragma once

#include <QByteArray>
#include <QList>

#include "core/MailTypes.h"

namespace eml {

struct Address {
  QString name;
  QString addr;
};

QString mimeExtension(const QString& mime);
QList<QByteArray> splitMultipart(const QByteArray& body,
                                 const QString& boundary);
Address parseAddress(const QString& value);
QStringList parseAddressList(const QString& value);

class Parser {
 public:
  static RawMail parse(const QByteArray& raw, const QString& sourceKey);
  static void parseEntity(const QByteArray& raw, int depth, RawMail* out);
};

}  // namespace eml
