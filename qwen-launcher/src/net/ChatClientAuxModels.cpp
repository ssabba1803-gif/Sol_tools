#include "net/ChatClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "core/NetDiagnostics.h"

namespace {

bool postOnlyStatus(int status, QNetworkReply::NetworkError err,
                    const QString& text) {
  Q_UNUSED(err);
  if (netdiag::isPostOnlyProxyText(text)) {
    return true;
  }
  return status == 405 || status == 501;
}

QString modelsErrorText(int status, QNetworkReply::NetworkError err,
                         const QString& errStr, const QByteArray& body,
                         const QString& url, bool allowSelfSigned,
                         bool bypassProxy) {
  const QString text = errStr + QStringLiteral(" ") +
                       QString::fromUtf8(body);
  if (postOnlyStatus(status, err, text)) {
    return netdiag::postOnlyModelsMessage();
  }
  return netdiag::describeFailure(url, status, err, errStr,
                                  allowSelfSigned, bypassProxy);
}

}  // namespace

void ChatClient::finishFetchModels(bool ok, int status, const QString& url,
                                   QNetworkReply::NetworkError err,
                                   const QString& errStr,
                                   const QByteArray& body) {
  if (!ok) {
    emit modelsError(modelsErrorText(status, err, errStr, body, url,
                                     m_allowSelfSigned, m_bypassProxy));
    return;
  }
  const QJsonArray arr = QJsonDocument::fromJson(body)
                             .object()
                             .value(QStringLiteral("data"))
                             .toArray();
  QStringList ids;
  for (const QJsonValue& v : arr) {
    const QString id = v.toObject().value(QStringLiteral("id")).toString();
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
