#pragma once

#include <QString>

namespace urlpolicy {

// Exact parsing: scheme http/https, empty userinfo, host localhost/127.0.0.1
// /::1 and a valid port. Prefix matching is never used.
bool isLocalUrl(const QString& url);
QString chatCompletionsUrl(const QString& baseUrl);
QString modelsUrl(const QString& baseUrl);
// Returns empty when the base URL is usable, otherwise a user-facing error.
QString checkBaseUrl(const QString& baseUrl);

}  // namespace urlpolicy
