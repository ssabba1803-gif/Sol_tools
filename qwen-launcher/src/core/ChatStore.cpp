#include "core/ChatStore.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>

#include "core/ChatStoreUtil.h"

ChatStore::ChatStore(const QString& dir) : m_dir(dir) { QDir().mkpath(m_dir); }

QString ChatStore::fileFor(const QString& id) const {
  return QDir(m_dir).filePath(id + QStringLiteral(".json"));
}

QString ChatStore::metaFor(const QString& id) const {
  return QDir(m_dir).filePath(id + QStringLiteral(".meta"));
}

Conversation ChatStore::create() const {
  Conversation c;
  c.id = QDateTime::currentDateTime().toString(
             QStringLiteral("yyyyMMdd-HHmmss-zzz")) +
         QStringLiteral("-") +
         QString::number(QRandomGenerator::global()->bounded(1000, 9999));
  c.updated = QDateTime::currentDateTime();
  return c;
}

bool ChatStore::save(const Conversation& c) const {
  if (!storeutil::validId(c.id)) {
    return false;
  }
  QDir().mkpath(m_dir);
  QJsonArray msgs;
  for (const ChatMessage& m : c.messages) {
    QJsonObject o;
    o.insert(QStringLiteral("role"), m.role);
    o.insert(QStringLiteral("text"), m.text);
    if (!m.images.isEmpty()) {
      o.insert(QStringLiteral("images"), QJsonArray::fromStringList(m.images));
    }
    msgs.append(o);
  }
  QJsonObject root = storeutil::summaryJson(c.id, c.title, c.updated);
  root.insert(QStringLiteral("messages"), msgs);
  const bool ok = storeutil::writeFileAtomic(
      fileFor(c.id), QJsonDocument(root).toJson(QJsonDocument::Indented));
  storeutil::writeFileAtomic(
      metaFor(c.id),
      QJsonDocument(storeutil::summaryJson(c.id, c.title, c.updated))
          .toJson(QJsonDocument::Compact));
  return ok;
}

Conversation ChatStore::load(const QString& id) const {
  Conversation c;
  if (!storeutil::validId(id)) {
    return c;
  }
  QFile f(fileFor(id));
  if (!f.open(QIODevice::ReadOnly)) {
    return c;
  }
  const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
  if (!doc.isObject()) {
    return c;
  }
  const QJsonObject root = doc.object();
  c.id = root.value(QStringLiteral("id")).toString(id);
  c.title = root.value(QStringLiteral("title")).toString();
  c.updated = QDateTime::fromString(
      root.value(QStringLiteral("updated")).toString(), Qt::ISODateWithMs);
  const QJsonArray msgs = root.value(QStringLiteral("messages")).toArray();
  for (const QJsonValue& v : msgs) {
    const QJsonObject o = v.toObject();
    ChatMessage m;
    m.role = o.value(QStringLiteral("role")).toString();
    m.text = o.value(QStringLiteral("text")).toString();
    const QJsonArray imgs = o.value(QStringLiteral("images")).toArray();
    for (const QJsonValue& iv : imgs) {
      m.images.append(iv.toString());
    }
    c.messages.append(m);
  }
  return c;
}
