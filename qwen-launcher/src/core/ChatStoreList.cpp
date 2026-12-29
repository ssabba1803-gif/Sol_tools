#include "core/ChatStore.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

#include "core/ChatStoreUtil.h"

QVector<ConversationSummary> ChatStore::list() const {
  QVector<ConversationSummary> out;
  const QStringList files =
      QDir(m_dir).entryList({QStringLiteral("*.json")}, QDir::Files);
  for (const QString& name : files) {
    const QString id = name.left(name.size() - 5);
    QFile mf(metaFor(id));  // tiny sidecar avoids re-parsing big chats
    const bool hasMeta = mf.open(QIODevice::ReadOnly);
    QJsonObject o;
    if (hasMeta) {
      o = QJsonDocument::fromJson(mf.readAll()).object();
    }
    const QDateTime upd = QDateTime::fromString(
        o.value(QStringLiteral("updated")).toString(), Qt::ISODateWithMs);
    const bool metaOk = hasMeta && !o.isEmpty() && upd.isValid();
    if (metaOk) {
      out.append({id, o.value(QStringLiteral("title")).toString(), upd});
      continue;
    }
    const Conversation c = load(id);
    if (!c.id.isEmpty()) {
      out.append({c.id, c.title, c.updated});
    }
  }
  std::sort(out.begin(), out.end(),
            [](const ConversationSummary& a, const ConversationSummary& b) {
              return a.updated > b.updated;
            });
  return out;
}

bool ChatStore::remove(const QString& id) const {
  if (!storeutil::validId(id)) {
    return false;
  }
  QFile::remove(metaFor(id));
  return QFile::remove(fileFor(id));
}

int ChatStore::removeAll() const {
  int removed = 0;
  const QStringList files =
      QDir(m_dir).entryList({QStringLiteral("*.json")}, QDir::Files);
  for (const QString& name : files) {
    if (QFile::remove(QDir(m_dir).filePath(name))) {
      ++removed;
    }
  }
  const QStringList metas =
      QDir(m_dir).entryList({QStringLiteral("*.meta")}, QDir::Files);
  for (const QString& name : metas) {
    QFile::remove(QDir(m_dir).filePath(name));
  }
  return removed;
}
