#pragma once

#include <QByteArray>
#include <QNetworkReply>
#include <QString>

// Connection diagnostics for the local Qwen server: proxy bypass decision,
// POST-only transparent proxy detection, minimal POST probe and user-facing
// error hints (URL + status/error + what to check).
namespace netdiag {

// True for loopback / private IPv4 / single-label intranet hostnames.
bool isDirectHostUrl(const QString& url);

// Transparent proxy replies like "Only POST requests are supported ...".
bool isPostOnlyProxyText(const QString& text);

// One-line failure: "<url> (<HTTP n | error>) — <hint>".
QString describeFailure(const QString& url, int httpStatus,
                        QNetworkReply::NetworkError error,
                        const QString& errorString, bool allowSelfSigned,
                        bool bypassProxy);

// Short actionable hint for a failed request (empty when none applies).
QString failureHint(int httpStatus, QNetworkReply::NetworkError error,
                    const QString& errorString, bool allowSelfSigned,
                    bool bypassProxy);

// Minimal POST /v1/chat/completions probe body (stream false, 1 token).
QByteArray postProbeBody(const QString& modelId);

QString postProbeOkMessage(int httpStatus, int ms);
QString postProbeModelHint();
QString postOnlyNoModelMessage();
QString postOnlyModelsMessage();

}  // namespace netdiag
