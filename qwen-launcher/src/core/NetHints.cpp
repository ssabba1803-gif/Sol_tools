#include "core/NetDiagnostics.h"

namespace netdiag {

QString failureHint(int status, QNetworkReply::NetworkError err,
                    const QString& errorString, bool allowSelfSigned,
                    bool bypassProxy);

namespace {

QString sslHint(bool allowSelfSigned) {
    if (allowSelfSigned) {
        return QStringLiteral("SSL 오류 — 인증서와 서버 주소를 확인하세요");
    }
    return QStringLiteral(
        "SSL 오류 — 사내 자체서명 인증서면 ⚙ 설정의 "
        "'자체서명 SSL 허용 (사내망)'을 켜 보세요");
}

QString proxyHint(bool bypassProxy) {
    if (bypassProxy) {
        return QStringLiteral("프록시 오류 — 프록시 설정을 확인하세요");
    }
    return QStringLiteral(
        "사내 프록시를 거치는 중 — ⚙ 설정의 "
        "'프록시 우회 (사내 직접 연결)'를 켜 보세요");
}

QString statusHint(int status) {
    if (status == 401 || status == 403) {
        return QStringLiteral("인증 실패 — API Key를 확인하세요");
    }
    if (status == 404) {
        return QStringLiteral(
            "경로 없음 — Base URL(/v1 포함 여부)을 확인하세요");
    }
    if (status == 405 || status == 501) {
        return QStringLiteral(
            "GET 미지원 서버 — POST 전용 프록시면 Model ID를 입력하고 "
            "다시 테스트하세요");
    }
    return QString();
}

}  // namespace

QString failureHint(int status, QNetworkReply::NetworkError err,
                    const QString& errorString, bool allowSelfSigned,
                    bool bypassProxy) {
    if (isPostOnlyProxyText(errorString)) {
        return QStringLiteral("이 서버는 POST 전용 프록시입니다 (GET 미지원)");
    }
    if (err == QNetworkReply::SslHandshakeFailedError) {
        return sslHint(allowSelfSigned);
    }
    if (err == QNetworkReply::ProxyAuthenticationRequiredError ||
        err == QNetworkReply::ProxyNotFoundError ||
        err == QNetworkReply::ProxyConnectionRefusedError ||
        err == QNetworkReply::ProxyTimeoutError) {
        return proxyHint(bypassProxy);
    }
    if (err == QNetworkReply::TimeoutError ||
        err == QNetworkReply::OperationCanceledError) {
        return QStringLiteral("시간 초과 — 서버 주소와 방화벽을 확인하세요");
    }
    if (err == QNetworkReply::ConnectionRefusedError) {
        return QStringLiteral("연결 거부 — Base URL의 호스트·포트를 확인하세요");
    }
    if (err == QNetworkReply::HostNotFoundError) {
        return QStringLiteral("호스트를 찾을 수 없음 — Base URL을 확인하세요");
    }
    return statusHint(status);
}

QString postProbeOkMessage(int httpStatus, int ms) {
    return QStringLiteral("%1 OK (POST 전용 프록시 · %2ms)")
        .arg(httpStatus)
        .arg(ms);
}

QString postProbeModelHint() {
    return QStringLiteral("서버 연결됨 · Model ID만 확인하세요");
}

QString postOnlyNoModelMessage() {
    return QStringLiteral(
        "이 서버는 POST 전용 프록시입니다. Model ID를 먼저 입력하고 "
        "다시 연결 테스트하세요.");
}

QString postOnlyModelsMessage() {
    return QStringLiteral(
        "POST 전용 프록시라 모델 목록 자동 조회 불가 — "
        "Model ID를 직접 입력하세요");
}

}  // namespace netdiag
