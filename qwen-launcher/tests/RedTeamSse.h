#pragma once

#include <QJsonArray>
#include <QJsonObject>

#include "Check.h"
#include "MockServer.h"
#include "core/SseParser.h"
#include "net/ChatClient.h"

inline void hostileSse() {
  SseParser p;
  QStringList d;
  bool done = false;
  // 1) 2.5MB unterminated line: buffer stays capped, parser recovers.
  const QByteArray junk(128, 'x');
  for (int i = 0; i < 20000; ++i) {
    p.feed(junk, d, done);
  }
  CHECK(p.bufferedBytes() < 2100 * 1024);
  CHECK(p.discarding());
  p.feed("\n" + sseEvent(QStringLiteral("after")), d, done);
  CHECK(d.join(QString()) == QStringLiteral("after"));
  // 2) broken JSON / deep nesting / invalid UTF-8: ignored, no crash.
  d.clear();
  p.feed("data: {broken\n", d, done);
  QByteArray deep = "data: {\"choices\":";
  deep += QByteArray(20000, '[');
  deep += QByteArray(20000, ']');
  deep += "}\n";
  p.feed(deep, d, done);
  QByteArray bad = "data: {\"choices\":[{\"delta\":{\"content\":\"";
  bad += QByteArray("\xff\xfe\x80", 3);
  bad += "\"}}]}\n";
  p.feed(bad, d, done);
  CHECK(d.isEmpty() && !done);
  // 3) emoji/Hangul split mid-UTF-8 byte: reassembled intact.
  SseParser p2;
  const QByteArray ev = sseEvent(QString::fromUtf8("한글 😀 끝"));
  for (const char c : ev) {
    p2.feed(QByteArray(1, c), d, done);
  }
  CHECK(d.join(QString()) == QString::fromUtf8("한글 😀 끝"));
  // 4) very large single SSE event delta (1MB) parses fine.
  d.clear();
  const QString big(1024 * 1024, QLatin1Char('A'));
  p2.feed(sseEvent(big), d, done);
  CHECK(d.size() == 1 && d.first().size() == big.size());
  // 5) [DONE] and garbage after it do not crash.
  p2.feed("data: [DONE]\n\nnoise\n", d, done);
  CHECK(done);
}

inline void clientHostile() {
  MockServer server;
  CHECK(server.start());
  int mode = 0;
  server.setHandler([&mode](QTcpSocket* sock, const MockRequest&) {
    if (mode == 0) {  // close immediately, empty response
      sock->disconnectFromHost();
      return;
    }
    if (mode == 1) {  // accept but never answer (timeout)
      return;
    }
    if (mode == 2) {  // only [DONE]
      sock->write(okHeader("text/event-stream"));
      sock->write("data: [DONE]\n\n");
      sock->disconnectFromHost();
      return;
    }
    sock->write(okHeader("text/event-stream"));
    sock->write("<html>not json at all</html>\n");
    sock->disconnectFromHost();
  });
  ChatClient c;
  c.setStreamTimeoutMs(300);
  QString err;
  int finished = 0;
  QString text;
  QObject::connect(&c, &ChatClient::streamError,
                   [&err](const QString& m) { err = m; });
  QObject::connect(&c, &ChatClient::streamFinished,
                   [&finished](bool) { ++finished; });
  QObject::connect(&c, &ChatClient::delta,
                   [&text](const QString& d) { text += d; });
  const QJsonObject body{{"model", "q"}, {"messages", QJsonArray{}}};
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return !err.isEmpty() || finished > 0; }, 3000));
  CHECK(!c.isStreaming());
  mode = 1;
  err.clear();
  finished = 0;
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return !err.isEmpty(); }, 3000));
  CHECK(err.contains(QStringLiteral("초")));
  mode = 2;
  err.clear();
  finished = 0;
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return finished > 0 || !err.isEmpty(); }, 3000));
  CHECK(text.isEmpty() && err.isEmpty());
  mode = 3;
  finished = 0;
  c.streamChat(server.baseUrl(), QString(), body);
  CHECK(waitUntil([&]() { return finished > 0 || !err.isEmpty(); }, 3000));
  CHECK(finished > 0 && err.isEmpty() && text.isEmpty());
}
