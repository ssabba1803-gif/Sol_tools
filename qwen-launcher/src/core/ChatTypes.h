#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

struct ChatMessage {
  QString role;  // "user" or "assistant"
  QString text;
  QStringList images;  // data:image/...;base64 URLs (multimodal user turn)

  ChatMessage() = default;
  ChatMessage(const QString& r, const QString& t,
              const QStringList& img = QStringList())
      : role(r), text(t), images(img) {}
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
