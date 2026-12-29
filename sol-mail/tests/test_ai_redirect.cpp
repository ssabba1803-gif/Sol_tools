#include <QSignalSpy>

#include "Check.h"
#include "MockServer.h"
#include "core/AiClient.h"

int runAiRedirectTests() {
  MockServer target;
  CHECK(target.start());
  MockServer origin;
  CHECK(origin.start());
  origin.setHandler([&target](QTcpSocket* s, const MockRequest&) {
    const QByteArray loc =
        target.baseUrl().toUtf8() + "/chat/completions";
    s->write("HTTP/1.1 302 Found\r\nLocation: " + loc +
             "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
    s->flush();
    s->disconnectFromHost();
  });
  AppSettings cfg;
  cfg.baseUrl = origin.baseUrl();
  cfg.modelId = QStringLiteral("qwen-test");
  cfg.timeoutSec = 2;
  AiClient client;
  client.setConfig(cfg);
  QSignalSpy spy(&client, &AiClient::classified);
  MailDetail d;
  d.row.id = 1;
  d.row.subject = QStringLiteral("redirect test");
  d.row.fromAddr = QStringLiteral("a@corp.com");
  d.bodyText = QStringLiteral("body");
  client.classifyMail(1, d);
  CHECK(waitUntil([&]() { return spy.count() >= 1; }));
  CHECK(spy.at(0).at(2).toBool() == false);
  CHECK(spy.at(0).at(3).toString().contains(QStringLiteral("302")));
  CHECK(target.requests.isEmpty());
  return g_failures;
}
