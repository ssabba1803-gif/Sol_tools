#include "net/ChatClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include "core/SseParser.h"
#include "core/UrlBuilder.h"

ChatClient::~ChatClient() {
  blockSignals(true);
  m_watchdog->stop();
  if (m_reply) {
    QNetworkReply* r = m_reply;
    m_reply = nullptr;
    r->disconnect(this);
    r->abort();
  }
  if (m_aux) {
    QNetworkReply* a = m_aux;
    m_aux = nullptr;
    a->disconnect(this);
    a->abort();
  }
  delete m_parser;
  m_parser = nullptr;
}

void ChatClient::startAux(const QString& url, const QString& key, int kind) {
  if (m_aux) {
    m_aux->disconnect(this);
    m_aux->abort();
    m_aux->deleteLater();
    m_aux = nullptr;
  }
  m_auxKind = kind;
  m_auxTimer.start();
  ++m_requests;
  QNetworkRequest req = makeRequest(url, key);
  req.setTransferTimeout(m_auxTimeoutMs);  // GET /models: fail fast
  m_aux = m_nam.get(req);
  connect(m_aux, &QNetworkReply::finished, this,
          &ChatClient::onAuxFinished);
}

void ChatClient::fetchModels(const QString& baseUrl, const QString& apiKey) {
  const QString url = api::modelsUrl(baseUrl);
  if (url.isEmpty()) {
    QTimer::singleShot(0, this, [this]() {
      emit modelsError(QStringLiteral("Base URL을 먼저 입력하세요."));
    });
    return;
  }
  startAux(url, apiKey, 1);
}

void ChatClient::testConnection(const QString& baseUrl,
                                const QString& apiKey) {
  const QString url = api::modelsUrl(baseUrl);
  if (url.isEmpty()) {
    QTimer::singleShot(0, this, [this]() {
      emit testFinished(false, 0,
                        QStringLiteral("Base URL을 먼저 입력하세요."));
    });
    return;
  }
  startAux(url, apiKey, 2);
}

void ChatClient::onAuxFinished() {
  QNetworkReply* r = m_aux;
  if (!r) {
    return;
  }
  m_aux = nullptr;
  const int ms = int(m_auxTimer.elapsed());
  const int status = r->attribute(
                         QNetworkRequest::HttpStatusCodeAttribute)
                         .toInt();
  const bool netOk = r->error() == QNetworkReply::NoError;
  const QString errStr = r->errorString();
  const QByteArray data = r->readAll();
  const int kind = m_auxKind;
  r->deleteLater();
  const bool ok = netOk && status >= 200 && status < 300;
  if (kind == 2) {
    const QString msg =
        ok ? QStringLiteral("%1 OK (응답 %2ms)").arg(status).arg(ms)
           : (status >= 400 ? QStringLiteral("HTTP %1 · %2")
                                  .arg(status)
                                  .arg(errStr)
                            : errStr);
    emit testFinished(ok, ms, msg);
    return;
  }
  if (!ok) {
    emit modelsError(status >= 400
                         ? QStringLiteral("HTTP %1 · %2").arg(status).arg(
                               errStr)
                         : errStr);
    return;
  }
  const QJsonDocument doc = QJsonDocument::fromJson(data);
  const QJsonArray arr = doc.object().value("data").toArray();
  QStringList ids;
  for (const QJsonValue& v : arr) {
    const QString id = v.toObject().value("id").toString();
    if (!id.isEmpty()) {
      ids.append(id);
    }
  }
  if (ids.isEmpty()) {
    emit modelsError(QStringLiteral("모델 목록 응답을 해석할 수 없습니다."));
    return;
  }
  emit modelsFetched(ids);
}
