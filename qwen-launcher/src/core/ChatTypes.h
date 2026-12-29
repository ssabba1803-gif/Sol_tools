#pragma once

#include <QDateTime>
#include <QString>
#include <QVector>

struct ChatMessage {
  QString role;  // "user" or "assistant"
  QString text;
};

struct Conversation {
  QString id;
  QString title;
  QDateTime updated;
  QVector<ChatMessage> messages;

  bool isEmpty() const { return id.isEmpty(); }
};

struct ConversationSummary {
  QString id;
  QString title;
  QDateTime updated;
};
