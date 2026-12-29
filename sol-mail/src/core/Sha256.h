#pragma once

#include <QByteArray>
#include <QString>

namespace sha256util {

QString sha256Hex(const QByteArray& data);
QString sha256File(const QString& path);

}  // namespace sha256util
