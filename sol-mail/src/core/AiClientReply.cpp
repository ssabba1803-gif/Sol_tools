#include "core/AiClient.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include "core/AiPrompts.h"
#include "core/UrlPolicy.h"

void AiClient::addPending(QNetworkReply* reply, Kind kind, qint64 mailId,
                          const QString& question) {
  Pending p;
  p.reply = reply;
  p.kind = kind;
  p.mailId = mailId;
  p.question = question;
  p.timer = new QTimer(this);
  p.timer->setSingleShot(true);
  p.timer->setInterval(m_cfg.timeoutSec * 1000);
  p.clock.start();
  connect(p.timer, &QTimer::timeout, this, [reply]() {
    reply->setProperty("solTimedOut", true);
    reply->abort();
  });
  p.timer->start();
  connect(reply, &QNetworkReply::finished, this,
          [this, reply]() { onReplyFinished(reply); });
  m_pending.append(p);
}

void AiClient::classifyMail(qint64 mailId, const MailDetail& mail) {
  postChat(Classify, mailId, QString(), aiprompts::classifySystem(),
           aiprompts::classifyUser(mail));
}

void AiClient::parseSearch(const QString& question) {
  postChat(Search, 0, question, aiprompts::searchSystem(),
           aiprompts::searchUser(question,
                                 QDateTime::currentMSecsSinceEpoch()));
}

void AiClient::fetchModels() {
  getJson(Models, urlpolicy::modelsUrl(m_cfg.baseUrl), QString());
}

void AiClient::testConnection() {
  getJson(Test, urlpolicy::modelsUrl(m_cfg.baseUrl), QString());
}

void AiClient::chatTest(const QString& question) {
  postChat(Chat, 0, question, aiprompts::chatSystem(),
           question.trimmed());
}

void AiClient::chatAssist(const QString& userPrompt) {
  postChat(Assist, 0, QString(), aiprompts::chatAssistSystem(), userPrompt);
}
