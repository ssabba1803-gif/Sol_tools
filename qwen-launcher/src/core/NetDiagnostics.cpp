#include "core/NetDiagnostics.h"

#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

namespace netdiag {

QString failureHint(int status, QNetworkReply::NetworkError err,
                    const QString& errorString, bool allowSelfSigned,
                    bool bypassProxy);

namespace {

bool isPrivateV4(const QHostAddress& a) {
    return a.isLoopback() ||
           a.isInSubnet(QHostAddress(QStringLiteral("10.0.0.0")), 8) ||
           a.isInSubnet(QHostAddress(QStringLiteral("172.16.0.0")), 12) ||
           a.isInSubnet(QHostAddress(QStringLiteral("192.168.0.0")), 16) ||
           a.isInSubnet(QHostAddress(QStringLiteral("169.254.0.0")), 16);
}

}  // namespace

bool isDirectHostUrl(const QString& url) {
    const QString host = QUrl(url).host().toLower();
    if (host.isEmpty()) {
        return false;
    }
    if (host == QLatin1String("localhost") || host == QLatin1String("::1") ||
        host == QLatin1String("[::1]") ||
        host.endsWith(QLatin1String(".local"))) {
        return true;
    }
    if (!host.contains(QLatin1Char('.'))) {
        return true;  // single-label intranet host name
    }
    QHostAddress addr;
    if (!addr.setAddress(host)) {
        return false;
    }
    if (addr.protocol() == QAbstractSocket::IPv4Protocol) {
        return isPrivateV4(addr);
    }
    return addr.isLoopback() ||
           addr.isInSubnet(QHostAddress(QStringLiteral("fc00::")), 7) ||
           addr.isInSubnet(QHostAddress(QStringLiteral("fe80::")), 10);
}

bool isPostOnlyProxyText(const QString& text) {
    const QString low = text.toLower();
    return low.contains(QLatin1String("only post")) ||
           low.contains(QLatin1String("post requests are supported"));
}

QString describeFailure(const QString& url, int httpStatus,
                        QNetworkReply::NetworkError error,
                        const QString& errorString, bool allowSelfSigned,
                        bool bypassProxy) {
    const QString detail = httpStatus >= 400
                               ? QStringLiteral("HTTP %1").arg(httpStatus)
                               : errorString;
    const QString hint = failureHint(httpStatus, error, errorString,
                                     allowSelfSigned, bypassProxy);
    if (hint.isEmpty()) {
        return QStringLiteral("%1 (%2)").arg(url, detail);
    }
    return QStringLiteral("%1 (%2) — %3").arg(url, detail, hint);
}

QByteArray postProbeBody(const QString& modelId) {
    QJsonObject msg;
    msg.insert(QStringLiteral("role"), QStringLiteral("user"));
    msg.insert(QStringLiteral("content"), QStringLiteral("hi"));
    QJsonObject root;
    root.insert(QStringLiteral("model"), modelId);
    root.insert(QStringLiteral("messages"), QJsonArray{ msg });
    root.insert(QStringLiteral("max_tokens"), 1);
    root.insert(QStringLiteral("stream"), false);
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

}  // namespace netdiag
