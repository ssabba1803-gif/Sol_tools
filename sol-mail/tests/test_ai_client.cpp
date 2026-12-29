#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>

#include "Check.h"
#include "MockServer.h"
#include "core/AiClient.h"

namespace {

QByteArray chatResponse(const QString& content) {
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

void replyJson(QTcpSocket* s, int status, const QByteArray& body) {
  const QByteArray head =
      "HTTP/1.1 " + QByteArray::number(status) + " X\r\n"
      "Content-Type: application/json\r\nContent-Length: " +
      QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n";
  s->write(head + body);
  s->flush();
  s->disconnectFromHost();
}

MailDetail sampleDetail() {
  MailDetail d;
  d.row.id = 7;
  d.row.subject = QStringLiteral("FPGA 타이밍 에러");
  d.row.fromName = QStringLiteral("김과장");
  d.row.fromAddr = QStringLiteral("kim@corp.com");
  d.row.toAddrs = QStringLiteral("me@corp.com");
  d.row.sentAt = QDateTime::currentMSecsSinceEpoch();
  d.bodyText = QStringLiteral("타이밍 위반 3건 확인 부탁드립니다.");
  return d;
}

}  // namespace

int runAiClientTests() {
  MockServer server;
  CHECK(server.start());
  AppSettings cfg;
  cfg.baseUrl = server.baseUrl();
  cfg.modelId = QStringLiteral("qwen-test");
  cfg.timeoutSec = 1;
  cfg.thinking = false;
  AiClient client;
  client.setConfig(cfg);
  int mode = 0;
  server.setHandler([&mode](QTcpSocket* s, const MockRequest&) {
    if (mode == 0) {
      replyJson(s, 200, chatResponse(QStringLiteral(
          "```json\n{\"priority\":\"waiting\",\"summary\":\"회신 대기\","
          "\"project\":\"FPGA\"}\n```")));
    } else if (mode == 1) {
      replyJson(s, 500, "{\"error\":\"boom\"}");
    } else if (mode == 2) {
      QTimer::singleShot(1600, s,
                         [s]() { replyJson(s, 200, chatResponse("{}")); });
    } else if (mode == 3) {
      QTimer::singleShot(2000, s,
                         [s]() { replyJson(s, 200, chatResponse("{}")); });
    } else if (mode == 4) {
      replyJson(s, 200, "{\"data\":[{\"id\":\"qwen3-30b\"},"
                        "{\"id\":\"qwen2.5-32b\"}]}");
    }
  });
  QSignalSpy clsSpy(&client, &AiClient::classified);
  client.classifyMail(7, sampleDetail());
  CHECK(waitUntil([&]() { return clsSpy.count() >= 1; }));
  CHECK(clsSpy.at(0).at(2).toBool() == true);
  const Classification got = clsSpy.at(0).at(1).value<Classification>();
  CHECK(got.valid && got.priority == Priority::Waiting &&
        got.summary == QStringLiteral("회신 대기"));
  CHECK(server.requests.last().path.endsWith(
      QStringLiteral("/v1/chat/completions")));
  CHECK(server.requests.last().body.contains("\"enable_thinking\":false"));
  CHECK(!server.requests.last().body.contains("\"stream\":true"));

  // HTTP 500 -> explicit failure.
  mode = 1;
  client.classifyMail(8, sampleDetail());
  CHECK(waitUntil([&]() { return clsSpy.count() >= 2; }));
  CHECK(clsSpy.at(1).at(2).toBool() == false);
  CHECK(clsSpy.at(1).at(3).toString().contains(QStringLiteral("HTTP 500")));

  // Timeout fallback: server delays 1.6s, timeout is 1s.
  mode = 2;
  QElapsedTimer timer;
  timer.start();
  client.classifyMail(9, sampleDetail());
  CHECK(waitUntil([&]() { return clsSpy.count() >= 3; }, 2500));
  const qint64 elapsed = timer.elapsed();
  CHECK(clsSpy.at(2).at(2).toBool() == false);
  CHECK(clsSpy.at(2).at(3).toString().contains(QStringLiteral("시간 초과")));
  CHECK(elapsed >= 900 && elapsed < 1550);
  std::cout << "timeout ms=" << elapsed << "\n";

  // Cancel safety: abort in-flight request, no crash, clean state.
  mode = 3;
  client.classifyMail(10, sampleDetail());
  QTimer::singleShot(80, &client, [&client]() { client.cancelAll(); });
  CHECK(waitUntil([&]() { return clsSpy.count() >= 4; }, 2500));
  CHECK(clsSpy.at(3).at(2).toBool() == false);
  CHECK(clsSpy.at(3).at(3).toString().contains(QStringLiteral("취소")));
  CHECK(!client.isBusy());

  mode = 4;
  QSignalSpy modelsSpy(&client, &AiClient::modelsFetched);
  client.fetchModels();
  CHECK(waitUntil([&]() { return modelsSpy.count() >= 1; }));
  CHECK(modelsSpy.at(0).at(0).toStringList().size() == 2);
  QSignalSpy testSpy(&client, &AiClient::testFinished);
  client.testConnection();
  CHECK(waitUntil([&]() { return testSpy.count() >= 1; }));
  CHECK(testSpy.at(0).at(0).toBool() == true);
  CHECK(testSpy.at(0).at(2).toString().contains(QStringLiteral("200 OK")));

  // Offline fallback: empty Base URL -> zero requests, graceful failure.
  const int before = client.requestCount();
  AppSettings offline = cfg;
  offline.baseUrl.clear();
  client.setConfig(offline);
  client.classifyMail(11, sampleDetail());
  CHECK(waitUntil([&]() { return clsSpy.count() >= 5; }));
  CHECK(clsSpy.at(4).at(2).toBool() == false);
  CHECK(clsSpy.at(4).at(3).toString().contains(QStringLiteral("Base URL")));
  CHECK(client.requestCount() == before);
  // Search intent parse failure fallback off-line.
  QSignalSpy searchSpy(&client, &AiClient::searchParsed);
  client.parseSearch(QStringLiteral("작년에 김과장이 보낸 메일"));
  CHECK(waitUntil([&]() { return searchSpy.count() >= 1; }));
  CHECK(searchSpy.at(0).at(1).toBool() == false);
  return g_failures;
}
