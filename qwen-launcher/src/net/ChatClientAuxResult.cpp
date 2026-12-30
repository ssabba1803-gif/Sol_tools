#include "net/ChatClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "core/NetDiagnostics.h"

namespace {

bool canProbePost(int status, QNetworkReply::NetworkError err,
                  const QString& errStr) {
  Q_UNUSED(status);
  Q_UNUSED(errStr);
  if (err == QNetworkReply::SslHandshakeFailedError ||
      err == QNetworkReply::TimeoutError ||
      err == QNetworkReply::OperationCanceledError ||
      err == QNetworkReply::HostNotFoundError ||
      err == QNetworkReply::ConnectionRefusedError ||
      err == QNetworkReply::ProxyAuthenticationRequiredError ||
      err == QNetworkReply::ProxyNotFoundError ||
      err == QNetworkReply::ProxyConnectionRefusedError ||
      err == QNetworkReply::ProxyTimeoutError) {
    return false;
  }
  return true;
}

bool looksPostOnly(int status, QNetworkReply::NetworkError err,
                   const QString& errStr) {
  Q_UNUSED(err);
  if (netdiag::isPostOnlyProxyText(errStr)) {
    return true;
  }
  return status == 405 || status == 501;
}

}  // namespace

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
  const QNetworkReply::NetworkError err = r->error();
  const bool netOk = err == QNetworkReply::NoError;
  const QString errStr = r->errorString();
  const QByteArray data = r->readAll();
  const int kind = m_auxKind;
  const QString url = m_auxUrl;
  r->deleteLater();
  const bool ok = netOk && status >= 200 && status < 300;
  if (kind == 3) {
    finishPostProbe(ok, status, ms, url, err, errStr, data);
    return;
  }
  if (kind == 2) {
    finishTestConnection(ok, status, ms, url, err, errStr);
    return;
  }
  finishFetchModels(ok, status, url, err, errStr, data);
}

void ChatClient::finishTestConnection(bool ok, int status, int ms,
                                      const QString& url,
                                      QNetworkReply::NetworkError err,
                                      const QString& errStr) {
  if (ok) {
    emit testFinished(true, ms,
                      QStringLiteral("%1 OK (응답 %2ms)").arg(status).arg(ms));
    return;
  }
  const bool postOnly = looksPostOnly(status, err, errStr);
  const bool modelEmpty = m_auxModel.isEmpty();
  if (postOnly && modelEmpty) {
    emit testFinished(false, ms, netdiag::postOnlyNoModelMessage());
    return;
  }
  if (!m_auxTriedPost && !modelEmpty &&
      canProbePost(status, err, errStr)) {
    startPostProbe();
    return;
  }
  emit testFinished(false, ms,
                    netdiag::describeFailure(url, status, err, errStr,
                                             m_allowSelfSigned,
                                             m_bypassProxy));
}

void ChatClient::finishPostProbe(bool ok, int status, int ms,
                                 const QString& url,
                                 QNetworkReply::NetworkError err,
                                 const QString& errStr,
                                 const QByteArray& body) {
  if (ok) {
    emit testFinished(true, ms, netdiag::postProbeOkMessage(status, ms));
    return;
  }
  if (status == 400 || status == 404) {
    emit testFinished(false, ms,
                      netdiag::postProbeModelHint() +
                          QStringLiteral(" (HTTP %1)").arg(status));
    return;
  }
  const QString full = errStr + QStringLiteral(" ") +
                       QString::fromUtf8(body).simplified().left(160);
  emit testFinished(false, ms,
                    netdiag::describeFailure(url, status, err, full,
                                             m_allowSelfSigned,
                                             m_bypassProxy));
}
