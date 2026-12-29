#include "core/UrlPolicy.h"

#include <QUrl>

namespace urlpolicy {

namespace {
bool localHost(const QString& host) {
  const QString h = host.toLower();
  return h == QStringLiteral("localhost") ||
         h == QStringLiteral("127.0.0.1") || h == QStringLiteral("::1");
}

QString joinBase(QString base) {
  base = base.trimmed();
  while (base.endsWith(QLatin1Char('/'))) {
    base.chop(1);
  }
  return base;
}
}  // namespace

bool isLocalUrl(const QString& url) {
  const QUrl u(url.trimmed(), QUrl::StrictMode);
  if (!u.isValid() || !u.userInfo().isEmpty()) {
    return false;
  }
  const QString scheme = u.scheme().toLower();
  if (scheme != QStringLiteral("http") && scheme != QStringLiteral("https")) {
    return false;
  }
  if (!u.query().isEmpty() || !u.fragment().isEmpty()) {
    return false;
  }
  const int port = u.port(-1);
  if (port == 0 || port > 65535) {
    return false;
  }
  return localHost(u.host());
}

QString chatCompletionsUrl(const QString& baseUrl) {
  const QString b = joinBase(baseUrl);
  if (b.isEmpty()) {
    return QString();
  }
  if (b.endsWith(QStringLiteral("/v1"))) {
    return b + QStringLiteral("/chat/completions");
  }
  if (b.contains(QStringLiteral("/v1/"))) {
    return b;
  }
  return b + QStringLiteral("/v1/chat/completions");
}

QString modelsUrl(const QString& baseUrl) {
  const QString b = joinBase(baseUrl);
  if (b.isEmpty()) {
    return QString();
  }
  if (b.endsWith(QStringLiteral("/v1"))) {
    return b + QStringLiteral("/models");
  }
  return b + QStringLiteral("/v1/models");
}

QString checkBaseUrl(const QString& baseUrl) {
  const QString b = baseUrl.trimmed();
  if (b.isEmpty()) {
    return QStringLiteral("Base URL이 비어 있습니다.");
  }
  const QUrl u(b, QUrl::StrictMode);
  if (!u.isValid()) {
    return QStringLiteral("Base URL 형식이 올바르지 않습니다.");
  }
  const QString scheme = u.scheme().toLower();
  if (scheme != QStringLiteral("http") && scheme != QStringLiteral("https")) {
    return QStringLiteral("Base URL은 http(s)만 허용합니다.");
  }
#ifdef SOL_MAIL_BLOCK_REMOTE_LLM
  if (!isLocalUrl(b)) {
    return QStringLiteral(
        "회사 보안 설정: 로컬 Qwen(127.0.0.1/localhost)만 허용합니다.");
  }
#endif
  return QString();
}

}  // namespace urlpolicy
