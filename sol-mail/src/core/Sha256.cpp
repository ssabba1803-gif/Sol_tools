#include "core/Sha256.h"

#include <QCryptographicHash>
#include <QFile>

namespace sha256util {

QString sha256Hex(const QByteArray& data) {
  return QString::fromLatin1(
      QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

QString sha256File(const QString& path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return QString();
  }
  QCryptographicHash h(QCryptographicHash::Sha256);
  if (!h.addData(&f)) {
    return QString();
  }
  return QString::fromLatin1(h.result().toHex());
}

}  // namespace sha256util
