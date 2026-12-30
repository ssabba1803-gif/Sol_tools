#include "Check.h"
#include "MockServer.h"
#include "net/ChatClient.h"

namespace {
void handleReq(QTcpSocket* sock, const MockRequest& req, int postMode) {
  const bool getModels = req.method == QStringLiteral("GET") &&
                         req.path == QStringLiteral("/v1/models");
  const bool postChat = req.method == QStringLiteral("POST") &&
                        req.path == QStringLiteral("/v1/chat/completions");
  if (getModels && postMode == 2) {
    sock->write(errorResponse(500, "{\"error\":\"boom\"}"));
  } else if (getModels) {
    sock->write(errorResponse(
        405, "Only POST requests are supported for transparent proxy"));
  } else if (postChat && postMode == 1) {
    sock->write(errorResponse(400, "{\"error\":\"model not found\"}"));
  } else if (postChat) {
    sock->write(okHeader("application/json"));
    sock->write("{\"id\":\"x\",\"choices\":[]}");
  } else {
    sock->write(errorResponse(404, "{\"error\":\"nf\"}"));
  }
  sock->disconnectFromHost();
}
}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  MockServer server;
  CHECK(server.start());
  int postMode = 0;  // 0 ok, 1 model 400, 2 server 500 on GET
  server.setHandler([&postMode](QTcpSocket* sock, const MockRequest& req) {
    handleReq(sock, req, postMode);
  });

  ChatClient c;
  c.setAuxTimeoutMs(3000);
  c.setNetworkOptions(true, false);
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
  // 1) GET 405 "Only POST" -> POST probe 200 -> success.
  c.testConnection(server.baseUrl(), QStringLiteral("sk"),
                   QStringLiteral("qwen-x"));
  CHECK(waitUntil([&]() { return tested; }, 4000));
  CHECK(ok && ms >= 0);
  CHECK(msg.contains(QStringLiteral("200 OK")));
  CHECK(msg.contains(QStringLiteral("POST 전용 프록시")));
  CHECK(server.requests.size() == 2);
  CHECK(server.requests.at(0).method == QStringLiteral("GET"));
  const MockRequest& probe = server.requests.at(1);
  CHECK(probe.method == QStringLiteral("POST"));
  CHECK(probe.path == QStringLiteral("/v1/chat/completions"));
  const QJsonObject sent = QJsonDocument::fromJson(probe.body).object();
  CHECK(sent.value(QStringLiteral("model")).toString() ==
        QStringLiteral("qwen-x"));
  CHECK(sent.value(QStringLiteral("max_tokens")).toInt() == 1);
  CHECK(!sent.value(QStringLiteral("stream")).toBool(true));

  // 2) POST-only proxy without a Model ID -> clear guidance, no POST.
  server.requests.clear();
  tested = false;
  c.testConnection(server.baseUrl(), QStringLiteral("sk"));
  CHECK(waitUntil([&]() { return tested; }, 4000));
  CHECK(!ok);
  CHECK(msg.contains(QStringLiteral("POST 전용 프록시")));
  CHECK(msg.contains(QStringLiteral("Model ID")));
  CHECK(server.requests.size() == 1);

  // 3) POST probe 400 (model name wrong) -> "서버 연결됨 · Model ID만 확인".
  server.requests.clear();
  postMode = 1;
  tested = false;
  c.testConnection(server.baseUrl(), QStringLiteral("sk"),
                   QStringLiteral("wrong-model"));
  CHECK(waitUntil([&]() { return tested; }, 4000));
  CHECK(!ok);
  CHECK(msg.contains(QStringLiteral("서버 연결됨 · Model ID만 확인하세요")));
  CHECK(server.requests.size() == 2);

  // 4) Model list on a POST-only proxy -> friendly direct-input message.
  postMode = 0;
  QString mErr;
  QStringList models;
  QObject::connect(&c, &ChatClient::modelsFetched,
                   [&models](const QStringList& ids) { models = ids; });
  QObject::connect(&c, &ChatClient::modelsError,
                   [&mErr](const QString& m) { mErr = m; });
  c.fetchModels(server.baseUrl(), QStringLiteral("sk"));
  CHECK(waitUntil([&]() { return !mErr.isEmpty() || !models.isEmpty(); },
                  4000));
  CHECK(models.isEmpty());
  CHECK(mErr.contains(QStringLiteral("POST 전용 프록시")));
  CHECK(mErr.contains(QStringLiteral("Model ID를 직접 입력")));

  // 5) Ordinary HTTP 500 -> message carries URL, status and a hint.
  postMode = 2;
  mErr.clear();
  c.fetchModels(server.baseUrl(), QStringLiteral("sk"));
  CHECK(waitUntil([&]() { return !mErr.isEmpty(); }, 4000));
  CHECK(mErr.contains(server.baseUrl()));
  CHECK(mErr.contains(QStringLiteral("HTTP 500")));
  return finishTest("qwen_client_post_tests");
}
