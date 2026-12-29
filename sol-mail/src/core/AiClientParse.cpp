#include "core/AiClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

QString AiClient::extractContent(const QByteArray& body) const {
  const QJsonDocument doc = QJsonDocument::fromJson(body);
  if (!doc.isObject()) {
    return QString();
  }
  const QJsonArray choices =
      doc.object().value(QStringLiteral("choices")).toArray();
  if (choices.isEmpty()) {
    return QString();
  }
  const QJsonObject msg = choices.first()
                              .toObject()
                              .value(QStringLiteral("message"))
                              .toObject();
  QString content = msg.value(QStringLiteral("content")).toString();
  if (content.isEmpty()) {
    content = choices.first()
                  .toObject()
                  .value(QStringLiteral("text"))
                  .toString();
  }
  return content;
}

QStringList AiClient::parseModelIds(const QByteArray& body) const {
  QStringList ids;
  const QJsonDocument doc = QJsonDocument::fromJson(body);
  if (!doc.isObject()) {
    return ids;
  }
  const QJsonArray data =
      doc.object().value(QStringLiteral("data")).toArray();
  for (const QJsonValue& v : data) {
    const QString id = v.toObject().value(QStringLiteral("id")).toString();
    if (!id.isEmpty()) {
      ids.append(id);
    }
  }
  return ids;
}
