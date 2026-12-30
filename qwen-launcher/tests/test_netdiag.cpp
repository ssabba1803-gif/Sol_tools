#include "Check.h"
#include "core/NetDiagnostics.h"
#include "core/Settings.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  // Direct (proxy-bypassing) hosts.
  CHECK(netdiag::isDirectHostUrl(QStringLiteral("http://localhost:8000/v1")));
  CHECK(netdiag::isDirectHostUrl(QStringLiteral("http://127.0.0.1:8000/v1")));
  CHECK(netdiag::isDirectHostUrl(QStringLiteral("http://10.0.5.7:8000/v1")));
  CHECK(netdiag::isDirectHostUrl(QStringLiteral("http://172.16.0.9/v1")));
  CHECK(netdiag::isDirectHostUrl(QStringLiteral("http://192.168.0.12/v1")));
  CHECK(netdiag::isDirectHostUrl(QStringLiteral("http://qwen-server/v1")));
  CHECK(netdiag::isDirectHostUrl(QStringLiteral("http://box.local/v1")));
  CHECK(!netdiag::isDirectHostUrl(
      QStringLiteral("https://qwen.corp.com/v1")));
  CHECK(!netdiag::isDirectHostUrl(QStringLiteral("http://8.8.8.8/v1")));
  CHECK(!netdiag::isDirectHostUrl(QString()));

  // Transparent POST-only proxy detection.
  CHECK(netdiag::isPostOnlyProxyText(QStringLiteral(
      "Only POST requests are supported for transparent proxy")));
  CHECK(netdiag::isPostOnlyProxyText(
      QStringLiteral("POST requests are supported")));
  CHECK(!netdiag::isPostOnlyProxyText(QStringLiteral("boom")));

  // Failure hints include the requested URL.
  const QString url = QStringLiteral("https://qwen.corp.com/v1/models");
  QString m = netdiag::describeFailure(
      url, 0, QNetworkReply::SslHandshakeFailedError,
      QStringLiteral("SSL handshake failed"), false, true);
  CHECK(m.contains(url));
  CHECK(m.contains(QStringLiteral("자체서명 SSL 허용")));
  m = netdiag::describeFailure(url, 0,
                               QNetworkReply::SslHandshakeFailedError,
                               QStringLiteral("SSL"), true, true);
  CHECK(m.contains(url));
  CHECK(!m.contains(QStringLiteral("켜 보세요")));
  m = netdiag::describeFailure(url, 0,
                               QNetworkReply::ProxyAuthenticationRequiredError,
                               QStringLiteral("proxy"), false, false);
  CHECK(m.contains(QStringLiteral("프록시 우회")));
  m = netdiag::describeFailure(url, 0, QNetworkReply::TimeoutError,
                               QStringLiteral("timeout"), false, true);
  CHECK(m.contains(QStringLiteral("시간 초과")));
  m = netdiag::describeFailure(url, 401, QNetworkReply::UnknownContentError,
                               QStringLiteral("401"), false, true);
  CHECK(m.contains(QStringLiteral("HTTP 401")));
  CHECK(m.contains(QStringLiteral("API Key")));
  m = netdiag::describeFailure(url, 404, QNetworkReply::UnknownContentError,
                               QStringLiteral("404"), false, true);
  CHECK(m.contains(QStringLiteral("404")));
  CHECK(m.contains(QStringLiteral("/v1")));
  m = netdiag::describeFailure(
      url, 0, QNetworkReply::UnknownContentError,
      QStringLiteral("Only POST requests are supported"), false, true);
  CHECK(m.contains(QStringLiteral("POST 전용 프록시")));

  // POST probe body.
  const QJsonObject body =
      QJsonDocument::fromJson(netdiag::postProbeBody(
                                  QStringLiteral("qwen3-coder")))
          .object();
  CHECK(body.value(QStringLiteral("model")).toString() ==
        QStringLiteral("qwen3-coder"));
  CHECK(body.value(QStringLiteral("max_tokens")).toInt() == 1);
  CHECK(!body.value(QStringLiteral("stream")).toBool(true));
  const QJsonArray msgs = body.value(QStringLiteral("messages")).toArray();
  CHECK(msgs.size() == 1);
  CHECK(msgs.at(0).toObject().value(QStringLiteral("role")).toString() ==
        QStringLiteral("user"));

  // Fixed messages.
  CHECK(netdiag::postProbeOkMessage(200, 42).contains(
      QStringLiteral("200 OK (POST 전용 프록시 · 42ms)")));
  CHECK(netdiag::postProbeModelHint().contains(
      QStringLiteral("서버 연결됨 · Model ID만 확인하세요")));
  CHECK(netdiag::postOnlyNoModelMessage().contains(
      QStringLiteral("Model ID")));
  CHECK(netdiag::postOnlyModelsMessage().contains(
      QStringLiteral("Model ID를 직접 입력")));

  // New settings round-trip (proxy bypass default ON, self-signed OFF).
  AppSettings defaults;
  CHECK(defaults.bypassProxy);
  CHECK(!defaults.allowSelfSigned);
  QTemporaryDir dir;
  CHECK(dir.isValid());
  const QString file = dir.filePath(QStringLiteral("s.ini"));
  AppSettings s;
  s.bypassProxy = false;
  s.allowSelfSigned = true;
  s.workDir = QStringLiteral("C:/work");
  s.save(file);
  const AppSettings back = AppSettings::load(file);
  CHECK(!back.bypassProxy);
  CHECK(back.allowSelfSigned);
  CHECK(back.workDir == QStringLiteral("C:/work"));
  return finishTest("qwen_netdiag_tests");
}
