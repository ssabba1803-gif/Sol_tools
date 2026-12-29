#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>

namespace storeutil {

inline bool validId(const QString& id) {
  return !id.isEmpty() && !id.contains(QLatin1Char('/')) &&
         !id.contains(QLatin1Char('\\')) &&
         !id.contains(QStringLiteral(".."));
}

inline QJsonObject summaryJson(const QString& id, const QString& title,
                               const QDateTime& updated) {
  QJsonObject o;
  o.insert(QStringLiteral("id"), id);
  o.insert(QStringLiteral("title"), title);
  o.insert(QStringLiteral("updated"), updated.toString(Qt::ISODateWithMs));
  return o;
}

inline bool writeFileAtomic(const QString& path, const QByteArray& data) {
  QSaveFile f(path);
  if (!f.open(QIODevice::WriteOnly)) {
    return false;
  }
  f.write(data);
  return f.commit();
}

}  // namespace storeutil
