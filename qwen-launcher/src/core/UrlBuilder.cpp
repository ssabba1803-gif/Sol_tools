#include "core/UrlBuilder.h"

namespace api {

namespace {

QString stripBase(QString b) {
  b = b.trimmed();
  while (b.endsWith(QLatin1Char('/'))) {
    b.chop(1);
  }
  if (b.endsWith(QStringLiteral("/chat/completions"), Qt::CaseInsensitive)) {
    b.chop(int(qstrlen("/chat/completions")));
  }
  if (b.endsWith(QStringLiteral("/models"), Qt::CaseInsensitive)) {
    b.chop(int(qstrlen("/models")));
  }
  while (b.endsWith(QLatin1Char('/'))) {
    b.chop(1);
  }
  return b;
}

bool hasV1(const QString& b) {
  return b.endsWith(QStringLiteral("/v1"), Qt::CaseInsensitive);
}

}  // namespace

QString chatUrl(const QString& baseUrl) {
  const QString b = stripBase(baseUrl);
  if (b.isEmpty()) {
    return QString();
  }
  return hasV1(b) ? b + QStringLiteral("/chat/completions")
                  : b + QStringLiteral("/v1/chat/completions");
}

QString modelsUrl(const QString& baseUrl) {
  const QString b = stripBase(baseUrl);
  if (b.isEmpty()) {
    return QString();
  }
  return hasV1(b) ? b + QStringLiteral("/models")
                  : b + QStringLiteral("/v1/models");
}

}  // namespace api
