#pragma once

#include "Check.h"
#include "MockServer.h"
#include "net/ChatClient.h"

inline void clientTimeoutCases() {
  MockServer server;
  CHECK(server.start());
  int stalled = 0;
  server.setHandler([&stalled](QTcpSocket*, const MockRequest&) {
    ++stalled;  // accept and never answer -> client-side timeout
  });
  ChatClient c;
  c.setStreamTimeoutMs(250);
  QString err;
  int finished = 0;
  int aborted = 0;
  QObject::connect(&c, &ChatClient::streamError,
                   [&err](const QString& m) { err = m; });
  QObject::connect(&c, &ChatClient::streamFinished,
                   [&](bool ab) {
                     ++finished;
                     aborted += ab ? 1 : 0;
                   });
  const QJsonObject body{{"model", "q"}, {"messages", QJsonArray{}}};
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(c.isStreaming());
  CHECK(waitUntil([&]() { return !err.isEmpty() || finished > 0; }, 3000));
  // OperationCanceledError/TimeoutError without abort() is a timeout error,
  // not a user stop (streamFinished(true)).
  CHECK(!err.isEmpty());
  CHECK(err.contains(QStringLiteral("시간 초과")));
  CHECK(finished == 0 && aborted == 0);
  CHECK(!c.isStreaming());
  CHECK(stalled == 1);

  // The client is reusable right after the timeout.
  server.setHandler([](QTcpSocket* sock, const MockRequest&) {
    streamPieces(sock, {QStringLiteral("again")}, 10);
  });
  err.clear();
  finished = 0;
  aborted = 0;
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return finished > 0 || !err.isEmpty(); }, 3000));
  CHECK(finished == 1 && err.isEmpty());
  CHECK(!c.isStreaming());
}
