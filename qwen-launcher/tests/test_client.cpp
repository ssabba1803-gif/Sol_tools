#include "Check.h"
#include "MockServer.h"
#include "core/PromptBuilder.h"
#include "core/Settings.h"
#include "net/ChatClient.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  AppSettings s;
  s.baseUrl = QStringLiteral("http://127.0.0.1/v1");
  const QJsonObject body = api::buildChatBody(
      s, {{QStringLiteral("user"), QStringLiteral("hi")}});
  // 1) Empty Base URL -> error, zero network requests.
  {
    ChatClient c;
    QString err;
    QObject::connect(&c, &ChatClient::streamError,
                     [&err](const QString& m) { err = m; });
    c.streamChat(QString(), QString(), body);
    CHECK(waitUntil([&]() { return !err.isEmpty(); }));
    CHECK(c.requestCount() == 0 && err.contains(QStringLiteral("Base URL")));
  }
  // 2) SSE streaming from mock 127.0.0.1 server.
  MockServer server;
  CHECK(server.start());
  int mode = 0;  // 0 stream, 1 slow, 2 error 500, 3 models ok
  server.setHandler([&mode](QTcpSocket* sock, const MockRequest& req) {
    if (mode == 3) {
      sock->write(okHeader("application/json"));
      sock->write("{\"data\":[{\"id\":\"qwen-a\"},{\"id\":\"qwen-b\"}]}");
      sock->disconnectFromHost();
      return;
    }
    if (mode == 2) {
      sock->write(errorResponse(500, "{\"error\":\"boom\"}"));
      sock->disconnectFromHost();
      return;
    }
    if (mode == 1) {
      streamPieces(sock,
                   {QStringLiteral("part1"), QStringLiteral("part2")},
                   600);
      return;
    }
    Q_UNUSED(req);
    streamPieces(sock, {QStringLiteral("Hel"), QStringLiteral("lo "),
                        QStringLiteral("세계")},
                 40);
  });

  {
    ChatClient c;
    QString text;
    int finished = 0;
    bool abortedFlag = true;
    QObject::connect(&c, &ChatClient::delta,
                     [&text](const QString& d) { text += d; });
    QObject::connect(&c, &ChatClient::streamFinished,
                     [&](bool ab) {
                       abortedFlag = ab;
                       ++finished;
                     });
    c.streamChat(server.baseUrl(), QStringLiteral("sk-test"), body);
    CHECK(c.isStreaming());
    CHECK(waitUntil([&]() { return finished > 0; }, 4000));
    CHECK(text == QStringLiteral("Hello 세계") && !abortedFlag);
    CHECK(c.requestCount() == 1);
    CHECK(server.requests.size() == 1);
    const MockRequest& req = server.requests.last();
    CHECK(req.method == QStringLiteral("POST"));
    CHECK(req.path == QStringLiteral("/v1/chat/completions"));
    CHECK(req.headers.contains("Bearer sk-test"));
    const QJsonObject sent = QJsonDocument::fromJson(req.body).object();
    CHECK(sent.value("stream").toBool());
    CHECK(sent.value("model").toString() == s.modelId);

    // 3) Cancel mid-stream -> aborted finished, no later deltas.
    mode = 1;
    text.clear();
    finished = 0;
    abortedFlag = false;
    server.requests.clear();
    c.streamChat(server.baseUrl(), QString(), body);
    CHECK(waitUntil([&]() { return !text.isEmpty(); }, 3000));
    c.abort();
    CHECK(waitUntil([&]() { return finished > 0; }, 2000));
    CHECK(abortedFlag);
    const QString partial = text;
    pump(900);
    CHECK(text == partial);
    CHECK(!text.contains(QStringLiteral("part2")));

      mode = 2;  // 4) HTTP 500 -> streamError with status
    QString err;
    QObject::connect(&c, &ChatClient::streamError,
                     [&err](const QString& m) { err = m; });
    c.streamChat(server.baseUrl(), QString(), body);
    CHECK(waitUntil([&]() { return !err.isEmpty(); }, 3000));
    CHECK(err.contains(QStringLiteral("HTTP 500")));

    // 5) /v1/models list.
    mode = 3;
    QStringList models;
    QString mErr;
    QObject::connect(&c, &ChatClient::modelsFetched,
                     [&models](const QStringList& ids) { models = ids; });
    QObject::connect(&c, &ChatClient::modelsError,
                     [&mErr](const QString& m) { mErr = m; });
    c.fetchModels(server.baseUrl(), QStringLiteral("sk-test"));
    CHECK(waitUntil([&]() { return !models.isEmpty() || !mErr.isEmpty(); },
                    3000));
    CHECK(models == QStringList({QStringLiteral("qwen-a"),
                                 QStringLiteral("qwen-b")}));
    CHECK(server.requests.last().path == QStringLiteral("/v1/models"));
    CHECK(server.requests.last().method == QStringLiteral("GET"));

    // 6) Connection test (success + failure timing message).
    bool tested = false;
    bool ok = false;
    int ms = -1;
    QString msg;
    QObject::connect(&c, &ChatClient::testFinished,
                     [&](bool o, int t, const QString& m) {
                       tested = true;
                       ok = o;
                       ms = t;
                       msg = m;
                     });
    c.testConnection(server.baseUrl(), QString());
    CHECK(waitUntil([&]() { return tested; }, 3000));
    CHECK(ok && ms >= 0);
    CHECK(msg.contains(QStringLiteral("200 OK")));

    mode = 2;
    tested = false;
    c.testConnection(server.baseUrl(), QString());
    CHECK(waitUntil([&]() { return tested; }, 3000));
    CHECK(!ok && msg.contains(QStringLiteral("500")));

    const int before = c.requestCount();
    tested = false;
    c.testConnection(QString(), QString());
    CHECK(waitUntil([&]() { return tested; }, 1000));
    CHECK(!ok);
    CHECK(c.requestCount() == before);
  }
  return finishTest("sol_client_tests");
}
