#include "net/ChatClient.h"

#include <QJsonDocument>
#include <QNetworkRequest>
#include <QTimer>

#include "core/SseParser.h"
#include "core/UrlBuilder.h"

ChatClient::ChatClient(QObject* parent)
    : QObject(parent), m_parser(new SseParser()) {
  m_watchdog = new QTimer(this);
  m_watchdog->setSingleShot(true);
  connect(m_watchdog, &QTimer::timeout, this, &ChatClient::onWatchdog);
}

QNetworkRequest ChatClient::makeRequest(const QString& url,
                                        const QString& key) const {
  QNetworkRequest req{QUrl(url)};
  req.setRawHeader("Content-Type", "application/json");
  if (!key.trimmed().isEmpty()) {
    req.setRawHeader("Authorization",
                     "Bearer " + key.trimmed().toUtf8());
  }
  return req;
}

void ChatClient::streamChat(const QString& baseUrl, const QString& apiKey,
                            const QJsonObject& body) {
  if (m_reply) {
    emit streamError(QStringLiteral("이미 응답을 받는 중입니다."));
    return;
  }
  const QString url = api::chatUrl(baseUrl);
  if (url.isEmpty()) {
    QTimer::singleShot(0, this, [this]() {
      emit streamError(QStringLiteral(
          "Base URL이 비어 있습니다. ⚙ 설정에서 사내 로컬 Qwen 주소를 "
          "입력하세요."));
    });
    return;
  }
  m_aborted = false;
  m_timedOut = false;
  m_parser->reset();
  ++m_requests;
  const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
  QNetworkRequest req = makeRequest(url, apiKey);
  req.setTransferTimeout(m_streamTimeoutMs);
  m_reply = m_nam.post(req, payload);
  m_watchdog->start(m_streamTimeoutMs + 1000);
  connect(m_reply, &QNetworkReply::readyRead, this,
          &ChatClient::onStreamReadyRead);
  connect(m_reply, &QNetworkReply::finished, this,
          &ChatClient::onStreamFinished);
}

void ChatClient::onStreamReadyRead() {
  if (!m_reply) {
    return;
  }
  m_watchdog->start(m_streamTimeoutMs + 1000);
  QStringList deltas;
  bool done = false;
  m_parser->feed(m_reply->readAll(), deltas, done);
  for (const QString& d : deltas) {
    emit delta(d);
  }
}

void ChatClient::onWatchdog() {
  if (!m_reply) {
    return;
  }
  m_timedOut = true;
  m_reply->abort();
}

void ChatClient::onStreamFinished() {
  QNetworkReply* r = m_reply;
  if (!r) {
    return;
  }
  QStringList deltas;
  bool done = false;
  if (r->isOpen()) {
    m_parser->feed(r->readAll(), deltas, done);
  }
  for (const QString& d : deltas) {
    emit delta(d);
  }
  const QNetworkReply::NetworkError err = r->error();
  const int status = r->attribute(
                         QNetworkRequest::HttpStatusCodeAttribute)
                         .toInt();
  const QString errStr = r->errorString();
  // OperationCanceledError (or TimeoutError) without our own abort() is
  // Qt's transfer timeout, not a user stop — report it as a timeout.
  const bool wasAborted = m_aborted;
  const bool cancelTimeout =
      !wasAborted && (err == QNetworkReply::OperationCanceledError ||
                      err == QNetworkReply::TimeoutError);
  r->deleteLater();
  m_reply = nullptr;
  m_watchdog->stop();
  const bool timedOut = m_timedOut;
  m_timedOut = false;
  if (timedOut || cancelTimeout) {
    const QString secs =
        QString::number(m_streamTimeoutMs / 1000.0, 'g', 4);
    emit streamError(QStringLiteral(
        "응답이 %1초 동안 없어 시간 초과로 요청을 중단했습니다.").arg(secs));
    return;
  }
  if (wasAborted) {
    emit streamFinished(true);
    return;
  }
  if (err != QNetworkReply::NoError || status >= 400) {
    QString msg = status >= 400
                      ? QStringLiteral("HTTP %1: %2").arg(status).arg(errStr)
                      : errStr;
    emit streamError(msg);
    return;
  }
  emit streamFinished(false);
}

void ChatClient::abort() {
  if (!m_reply) {
    return;
  }
  m_aborted = true;
  QNetworkReply* r = m_reply;
  m_reply = nullptr;
  m_watchdog->stop();
  r->disconnect(this);  // drop late readyRead/finished from the old reply
  r->abort();
  r->deleteLater();
  emit streamFinished(true);
}
