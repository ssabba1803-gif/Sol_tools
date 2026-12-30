#include "net/ChatClient.h"

#include <QJsonDocument>
#include <QNetworkRequest>
#include <QTimer>

#include "core/NetDiagnostics.h"
#include "core/SseParser.h"

namespace {
constexpr int kTailCap = 4096;
}  // namespace

void ChatClient::appendTail(const QByteArray& data) {
  m_rawTail.append(data);
  if (m_rawTail.size() > kTailCap) {
    m_rawTail = m_rawTail.right(kTailCap);
  }
}

void ChatClient::noteLength() {
  if (m_lengthNoted || !m_parser || !m_parser->lengthLimited()) return;
  m_lengthNoted = true;
  emit delta(QStringLiteral(
      "\n\n⚠ 응답이 최대 토큰 한도에 도달해 잘렸습니다 (finish_reason=length). "
      "이어서 요청하면 계속 이어서 답합니다."));
}

void ChatClient::finishEarly(bool aborted) {
  QNetworkReply* r = m_reply;
  if (!r) return;
  m_reply = nullptr;
  m_watchdog->stop();
  r->disconnect(this);
  r->abort();
  r->deleteLater();
  emit streamFinished(aborted);
}

void ChatClient::onStreamReadyRead() {
  if (!m_reply) return;
  m_watchdog->start(m_streamTimeoutMs + 1000);
  const QByteArray chunk = m_reply->readAll();
  appendTail(chunk);
  QStringList deltas;
  bool done = false;
  m_parser->feed(chunk, deltas, done);
  for (const QString& d : deltas) emit delta(d);
  if (!done) return;
  // [DONE] ends the stream at once instead of waiting for the socket or
  // the 75s watchdog.
  noteLength();
  finishEarly(false);
}

void ChatClient::onStreamFinished() {
  QNetworkReply* r = m_reply;
  if (!r) return;
  QStringList deltas;
  bool done = false;
  if (r->isOpen()) {
    const QByteArray tail = r->readAll();
    appendTail(tail);
    m_parser->feed(tail, deltas, done);
  }
  m_parser->finish(deltas, done);
  for (const QString& d : deltas) emit delta(d);
  noteLength();
  const QNetworkReply::NetworkError err = r->error();
  const int status = r->attribute(QNetworkRequest::HttpStatusCodeAttribute)
                         .toInt();
  const QString errStr = r->errorString();
  const QString snippet = QString::fromUtf8(m_rawTail).simplified().left(300);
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
  const bool failed = err != QNetworkReply::NoError || status >= 400;
  if (!failed) {
    emit streamFinished(false);
    return;
  }
  const QString detail = snippet.isEmpty() ? errStr : snippet;
  const QString hint = netdiag::failureHint(
      status, err, errStr, m_allowSelfSigned, m_bypassProxy);
  QString msg = status >= 400
                    ? QStringLiteral("HTTP %1: %2").arg(status).arg(detail)
                    : detail;
  if (!hint.isEmpty()) {
    msg = QStringLiteral("%1 (%2) — %3").arg(m_streamUrl, msg, hint);
  }
  emit streamError(msg);
}
