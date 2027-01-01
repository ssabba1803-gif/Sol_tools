#include "core/AiClient.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include "core/AiPrompts.h"
#include "core/UrlPolicy.h"

namespace {

// Returns (ok, message) for the test-chat reply: the answer text itself on
// success, otherwise the request error or a note about an empty body.
QPair<bool, QString> chatOutcome(const QString& error, const QString& content) {
  if (!error.isEmpty()) {
    return qMakePair(false, error);
  }
  const QString text = content.trimmed();
  if (text.isEmpty()) {
    return qMakePair(false, QStringLiteral("응답 본문이 비어 있습니다."));
  }
  return qMakePair(true, text);
}

}  // namespace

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
  if (p.kind == Chat) {
    const QString content = error.isEmpty() ? extractContent(body) : QString();
    const QPair<bool, QString> chat = chatOutcome(error, content);
    emit chatFinished(chat.first, int(elapsed), chat.second);
    return;
  }
  if (p.kind == Assist) {
    const QString content = error.isEmpty() ? extractContent(body) : QString();
    const QPair<bool, QString> out = chatOutcome(error, content);
    emit chatAssistFinished(out.first, int(elapsed), out.second);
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
