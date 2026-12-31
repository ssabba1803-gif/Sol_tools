#include <QApplication>
#include <QElapsedTimer>
#include <QSignalSpy>

#include "Check.h"
#include "MockReplies.h"
#include "MockServer.h"
#include "core/AiClient.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  MockServer server;
  CHECK(server.start());
  AppSettings cfg;
  cfg.baseUrl = server.baseUrl();
  cfg.modelId = QStringLiteral("qwen-test");
  cfg.timeoutSec = 2;
  AiClient client;
  client.setConfig(cfg);
  int mode = 0;
  server.setHandler([&mode](QTcpSocket* s, const MockRequest&) {
    if (mode == 0) {
      replyJson(s, 200, chatResponse(QStringLiteral("네, 연결됐습니다.")));
      return;
    }
    if (mode == 1) {
      replyJson(s, 500, "{\"error\":\"no model loaded\"}");
      return;
    }
    replyJson(s, 200, chatResponse(QString()));
  });
  QSignalSpy chatSpy(&client, &AiClient::chatFinished);
  // ① Real reply with latency, through POST /v1/chat/completions.
  client.chatTest(QStringLiteral("연결됐어?"));
  CHECK(waitUntil([&]() { return chatSpy.count() >= 1; }, 5000));
  CHECK(chatSpy.at(0).at(0).toBool() == true);
  CHECK(chatSpy.at(0).at(1).toInt() >= 0);
  CHECK(chatSpy.at(0).at(2).toString().contains(QStringLiteral("연결됐습니다")));
  CHECK(server.requests.last().path.endsWith(
      QStringLiteral("/v1/chat/completions")));
  CHECK(server.requests.last().body.contains("연결됐어?"));
  CHECK(server.requests.last().body.contains("\"stream\":false"));
  CHECK(server.requests.last().body.contains("\"enable_thinking\":false"));

  // ② HTTP 500 -> failure with the reason.
  mode = 1;
  client.chatTest(QStringLiteral("두 번째"));
  CHECK(waitUntil([&]() { return chatSpy.count() >= 2; }, 5000));
  CHECK(chatSpy.at(1).at(0).toBool() == false);
  CHECK(chatSpy.at(1).at(2).toString().contains(QStringLiteral("HTTP 500")));

  // ③ Empty answer body is reported instead of a blank bubble.
  mode = 2;
  client.chatTest(QStringLiteral("빈 응답"));
  CHECK(waitUntil([&]() { return chatSpy.count() >= 3; }, 5000));
  CHECK(chatSpy.at(2).at(0).toBool() == false);
  CHECK(chatSpy.at(2).at(2).toString().contains(QStringLiteral("비어")));

  // ④ Missing Base URL fails fast without touching the network.
  AppSettings none;
  none.modelId = QStringLiteral("qwen-test");
  client.setConfig(none);
  const int before = server.requests.size();
  client.chatTest(QStringLiteral("설정 없음"));
  CHECK(waitUntil([&]() { return chatSpy.count() >= 4; }, 3000));
  CHECK(chatSpy.at(3).at(0).toBool() == false);
  CHECK(!chatSpy.at(3).at(2).toString().isEmpty());
  CHECK(server.requests.size() == before);
  return finishTest("sol_chat_tests");
}
