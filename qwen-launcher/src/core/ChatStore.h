#pragma once

#include <QString>
#include <QVector>

#include "core/ChatTypes.h"

class ChatStore {
 public:
  explicit ChatStore(const QString& dir);

  QString dir() const { return m_dir; }
  Conversation create() const;
  bool save(const Conversation& c) const;
  Conversation load(const QString& id) const;
  QVector<ConversationSummary> list() const;
  bool remove(const QString& id) const;
  int removeAll() const;

 private:
  QString fileFor(const QString& id) const;
  QString metaFor(const QString& id) const;
  QString m_dir;
};
