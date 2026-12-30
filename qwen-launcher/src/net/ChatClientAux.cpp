#include "net/ChatClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QSslError>
#include <QTimer>

#include "core/NetDiagnostics.h"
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

void ChatClient::setNetworkOptions(bool bypassProxy, bool allowSelfSigned) {
  m_bypassProxy = bypassProxy;
  m_allowSelfSigned = allowSelfSigned;
}

void ChatClient::applyNetworkOptions(const QString& url) {
  const bool direct = m_bypassProxy || netdiag::isDirectHostUrl(url);
  m_nam.setProxy(direct ? QNetworkProxy(QNetworkProxy::NoProxy)
                        : QNetworkProxy(QNetworkProxy::DefaultProxy));
}

void ChatClient::wireSslIgnore(QNetworkReply* reply) {
  if (!m_allowSelfSigned || !reply) {
    return;
  }
  connect(reply, &QNetworkReply::sslErrors, this,
          [this](const QList<QSslError>&) {
            if (m_aux) {
              m_aux->ignoreSslErrors();
            }
            if (m_reply) {
              m_reply->ignoreSslErrors();
            }
          });
}

void ChatClient::beginAux(const QNetworkRequest& req, bool post,
                          const QByteArray& body, int kind) {
  if (m_aux) {
    m_aux->disconnect(this);
    m_aux->abort();
    m_aux->deleteLater();
    m_aux = nullptr;
  }
  m_auxKind = kind;
  m_auxTimer.start();
  ++m_requests;
  applyNetworkOptions(req.url().toString());
  QNetworkRequest r = req;
  r.setTransferTimeout(m_auxTimeoutMs);
  m_aux = post ? m_nam.post(r, body) : m_nam.get(r);
  connect(m_aux, &QNetworkReply::finished, this,
          &ChatClient::onAuxFinished);
  wireSslIgnore(m_aux);
}

void ChatClient::startAux(const QString& url, const QString& key, int kind) {
  m_auxUrl = url;
  beginAux(makeRequest(url, key), false, QByteArray(), kind);
}

void ChatClient::startPostProbe() {
  m_auxTriedPost = true;
  m_auxUrl = api::chatUrl(m_auxBaseUrl);
  const QByteArray body = netdiag::postProbeBody(m_auxModel);
  beginAux(makeRequest(m_auxUrl, m_auxKey), true, body, 3);
}

void ChatClient::fetchModels(const QString& baseUrl, const QString& apiKey) {
  const QString url = api::modelsUrl(baseUrl);
  if (url.isEmpty()) {
    QTimer::singleShot(0, this, [this]() {
      emit modelsError(QStringLiteral("Base URL을 먼저 입력하세요."));
    });
    return;
  }
  m_auxTriedPost = false;
  m_auxBaseUrl = baseUrl;
  m_auxKey = apiKey;
  startAux(url, apiKey, 1);
}

void ChatClient::testConnection(const QString& baseUrl,
                                const QString& apiKey,
                                const QString& modelId) {
  const QString url = api::modelsUrl(baseUrl);
  if (url.isEmpty()) {
    QTimer::singleShot(0, this, [this]() {
      emit testFinished(false, 0,
                        QStringLiteral("Base URL을 먼저 입력하세요."));
    });
    return;
  }
  m_auxTriedPost = false;
  m_auxBaseUrl = baseUrl;
  m_auxKey = apiKey;
  m_auxModel = modelId.trimmed();
  startAux(url, apiKey, 2);
}
