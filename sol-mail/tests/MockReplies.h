#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QTcpSocket>

// HTTP reply helpers shared by the AI client tests.
// OpenAI-compatible reply body with one assistant message.
inline QByteArray chatResponse(const QString& content) {
  QJsonObject msg;
  msg.insert(QStringLiteral("role"), QStringLiteral("assistant"));
  msg.insert(QStringLiteral("content"), content);
  QJsonObject choice;
  choice.insert(QStringLiteral("message"), msg);
  QJsonArray choices;
  choices.append(choice);
  QJsonObject root;
  root.insert(QStringLiteral("choices"), choices);
  return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

// Writes a minimal HTTP/1.1 response and closes the socket.
inline void replyJson(QTcpSocket* s, int status, const QByteArray& body) {
  const QByteArray reason =
      status == 200 ? "OK" : (status == 404 ? "Not Found" : "Error");
  QByteArray head = "HTTP/1.1 " + QByteArray::number(status) + " " + reason +
                    "\r\nContent-Type: application/json\r\n"
                    "Content-Length: " +
                    QByteArray::number(body.size()) +
                    "\r\nConnection: close\r\n\r\n";
  s->write(head + body);
  s->flush();
  s->disconnectFromHost();
}

