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

void AiClient::onReplyFinished(QNetworkReply* reply) {
  int idx = -1;
  for (int i = 0; i < m_pending.size(); ++i) {
    if (m_pending.at(i).reply == reply) {
      idx = i;
      break;
    }
  }
  if (idx < 0) {
    reply->deleteLater();
    return;
  }
  Pending p = m_pending.at(idx);
  m_pending.removeAt(idx);
  p.timer->stop();
  p.timer->deleteLater();
  const int status =
      p.reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  const QNetworkReply::NetworkError netErr = p.reply->error();
  const QString errStr = p.reply->errorString();
  const bool timedOut = p.reply->property("solTimedOut").toBool();
  const bool aborted = p.reply->property("solAborted").toBool();
  const QByteArray body = p.reply->readAll();
  const qint64 elapsed = p.clock.elapsed();
  p.reply->deleteLater();
  QString error;
  if (timedOut) {
    error = QStringLiteral("AI 응답 시간 초과 (%1초)").arg(m_cfg.timeoutSec);
  } else if (aborted) {
    error = QStringLiteral("요청이 취소되었습니다.");
  } else if (status >= 200 && status < 300) {
    error.clear();
  } else if (status >= 300) {
    const QString snippet =
        QString::fromUtf8(body.left(160)).simplified();
    error = QStringLiteral("HTTP %1: %2").arg(status).arg(snippet);
  } else if (netErr != QNetworkReply::NoError) {
    error = errStr;
  }
  if (p.kind == Classify) {
    const QString content = error.isEmpty() ? extractContent(body) : QString();
    const Classification c = aiparse::parseClassification(content);
    const bool ok = error.isEmpty() && c.valid;
    const QString msg = !error.isEmpty()
                            ? error
                            : (c.valid ? QString()
                                       : QStringLiteral("분류 결과 파싱 실패"));
    emit classified(p.mailId, c, ok, msg);
    return;
  }
  if (p.kind == Search) {
    const AiSearchIntent intent =
        error.isEmpty() ? aiparse::parseSearchIntent(extractContent(body))
                        : AiSearchIntent();
    const bool ok = error.isEmpty() && intent.valid;
    const QString msg = !error.isEmpty()
                            ? error
                            : (intent.valid ? QString()
                                            : QStringLiteral("검색 질의 파싱 실패"));
    emit searchParsed(intent, ok, msg, p.question);
    return;
  }
  if (p.kind == Models) {
    finishModels(error.isEmpty() ? parseModelIds(body) : QStringList(), error);
    return;
  }
  const bool ok = error.isEmpty() && status >= 200 && status < 300;
  const QString msg = ok ? QStringLiteral("200 OK (응답 %1ms)").arg(elapsed)
                         : error;
  emit testFinished(ok, int(elapsed), msg);
}

void AiClient::finishModels(const QStringList& ids, const QString& error) {
  if (!error.isEmpty()) {
    emit modelsError(error);
    return;
  }
  if (ids.isEmpty()) {
    emit modelsError(QStringLiteral("모델 목록이 비어 있습니다."));
    return;
  }
  emit modelsFetched(ids);
}
