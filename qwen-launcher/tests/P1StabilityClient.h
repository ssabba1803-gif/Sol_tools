#pragma once

#include <QJsonArray>
#include <QJsonObject>

#include "Check.h"
#include "MockServer.h"
#include "core/SseParser.h"
#include "net/ChatClient.h"

inline void stabilityClientCases() {
  // SseParser: final line without newline + finish_reason=length.
  SseParser sp;
  QStringList d;
  bool done = false;
  sp.feed("data: {\"choices\":[{\"delta\":{\"content\":\"tail\"}}]}", d,
          done);
  CHECK(d.isEmpty());
  sp.finish(d, done);
  CHECK(d.join(QString()) == QStringLiteral("tail"));
  SseParser lp;
  d.clear();
  lp.feed("data: {\"choices\":[{\"delta\":{\"content\":\"x\"},"
          "\"finish_reason\":\"length\"}]}\n",
          d, done);
  CHECK(lp.lengthLimited());
  CHECK(!done);

  MockServer server;
  CHECK(server.start());
  int mode = 0;
  server.setHandler([&mode](QTcpSocket* sock, const MockRequest&) {
    if (mode == 2) {  // HTTP 500 with a JSON error body
      sock->write(errorResponse(500, "{\"error\":\"boom-body\"}"));
      sock->disconnectFromHost();
      return;
    }
    if (mode == 4) {  // HTTP 401 streaming error
      sock->write(errorResponse(401, "{\"error\":\"bad key\"}"));
      sock->disconnectFromHost();
      return;
    }
    sock->write(okHeader("text/event-stream"));
    if (mode == 0) {  // [DONE] but socket stays open (no disconnect)
      sock->write("data: [DONE]\n\n");
      sock->flush();
      return;
    }
    if (mode == 1) {  // finish_reason=length
      sock->write(
          "data: {\"choices\":[{\"delta\":{\"content\":\"cut\"},"
          "\"finish_reason\":\"length\"}]}\n\ndata: [DONE]\n\n");
      sock->flush();
      sock->disconnectFromHost();
      return;
    }
    // mode 3: last SSE line has no trailing newline
    sock->write("data: {\"choices\":[{\"delta\":{\"content\":\"last\"}}]}");
    sock->flush();
    sock->disconnectFromHost();
  });
  ChatClient c;
  c.setStreamTimeoutMs(6000);
  QString text;
  QString err;
  int finished = 0;
  QObject::connect(&c, &ChatClient::delta,
                   [&text](const QString& s) { text += s; });
  QObject::connect(&c, &ChatClient::streamError,
                   [&err](const QString& m) { err = m; });
  QObject::connect(&c, &ChatClient::streamFinished,
                   [&finished](bool) { ++finished; });
  const QJsonObject body{{"model", "q"}, {"messages", QJsonArray{}}};

  // [DONE] finishes at once instead of waiting for close / watchdog.
  QElapsedTimer t;
  t.start();
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return finished > 0 || !err.isEmpty(); }, 2000));
  CHECK(finished == 1 && err.isEmpty());
  CHECK(t.elapsed() < 1500);
  CHECK(!c.isStreaming());

  // finish_reason=length appends a visible notice.
  mode = 1;
  text.clear();
  finished = 0;
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return finished > 0 || !err.isEmpty(); }, 2000));
  CHECK(finished == 1 && err.isEmpty());
  CHECK(text.contains(QStringLiteral("cut")));
  CHECK(text.contains(QStringLiteral("finish_reason=length")));

  // Server error body is surfaced in the error message.
  mode = 2;
  err.clear();
  finished = 0;
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return finished > 0 || !err.isEmpty(); }, 2000));
  CHECK(err.contains(QStringLiteral("HTTP 500")));
  CHECK(err.contains(QStringLiteral("boom-body")));

  // A final line without a newline is still parsed on disconnect.
  mode = 3;
  text.clear();
  err.clear();
  finished = 0;
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return finished > 0 || !err.isEmpty(); }, 2000));
  CHECK(finished == 1 && err.isEmpty());
  CHECK(text == QStringLiteral("last"));
  // Streaming HTTP error carries the URL, status and an actionable hint.
  mode = 4;
  err.clear();
  finished = 0;
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return !err.isEmpty() || finished > 0; }, 3000));
  CHECK(err.contains(QStringLiteral("HTTP 401")));
  CHECK(err.contains(QStringLiteral("API Key")));
  CHECK(err.contains(QStringLiteral("/v1/chat/completions")));
}
