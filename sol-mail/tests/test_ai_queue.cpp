#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "Check.h"
#include "MockServer.h"
#include "core/AiClient.h"
#include "core/AiQueue.h"
#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"

namespace {

QByteArray replyBody(const QString& content) {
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

}  // namespace

int runAiQueueTests() {
  MockServer server;
  CHECK(server.start());
  server.setHandler([](QTcpSocket* s, const MockRequest&) {
    const QByteArray body = replyBody(QStringLiteral(
        "```json\n{\"priority\":\"waiting\",\"summary\":\"회신 대기\","
        "\"project\":\"FPGA\"}\n```"));
    const QByteArray head =
        "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
        "Content-Length: " +
        QByteArray::number(body.size()) +
        "\r\nConnection: close\r\n\r\n";
    s->write(head + body);
    s->flush();
    s->disconnectFromHost();
  });
  AppSettings cfg;
  cfg.baseUrl = server.baseUrl();
  cfg.modelId = QStringLiteral("qwen-test");
  cfg.timeoutSec = 2;
  AiClient client;
  client.setConfig(cfg);

  QTemporaryDir tmp;
  MailDatabase db;
  CHECK(db.open(tmp.path() + "/m.db"));
  AttachmentStore store(tmp.path() + "/att");
  MailImporter imp(db, store);
  for (int i = 0; i < 2; ++i) {
    RawMail m;
    m.sourceKey = QStringLiteral("q%1").arg(i);
    m.subject = QStringLiteral("대기 메일 %1").arg(i);
    m.fromAddr = QStringLiteral("x@corp.com");
    m.bodyText = QStringLiteral("본문");
    m.sentAt = 1800000000000LL + i;
    imp.importMail(m, 1000);
  }
  AiQueue queue(&db, &client);
  QSignalSpy qSpy(&queue, &AiQueue::mailClassified);
  queue.enqueue({1, 2});
  CHECK(waitUntil([&]() { return qSpy.count() >= 2 && !queue.isBusy(); }));
  MailQuery pq;
  pq.priority = int(Priority::Waiting);
  CHECK(db.listMails(pq).size() == 2);
  CHECK(db.listMails(pq).first().aiSummary == QStringLiteral("회신 대기"));
  // stop() cancels in-flight work safely.
  queue.stop();
  pump(50);
  CHECK(!queue.isBusy());
  return g_failures;
}
