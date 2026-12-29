#include "core/SearchQuery.h"

#include <QRegularExpression>

QStringList searchTokens(const QString& text) {
  QStringList out;
  static const QRegularExpression splitter(QStringLiteral("[\\s,]+"));
  static const QRegularExpression unsafe(
      QStringLiteral("[\"*()^:{}\\[\\]\\\\]"));
  static const QRegularExpression word(
      QStringLiteral("[A-Za-z0-9가-힣]"));
  const QStringList raw = text.split(splitter, Qt::SkipEmptyParts);
  for (const QString& part : raw) {
    QString t = part;
    t.remove(unsafe);
    t = t.trimmed();
    if (t.isEmpty()) {
      continue;
    }
    if (!t.contains(word)) {
      continue;
    }
    const QString upper = t.toUpper();
    const bool op = upper == QStringLiteral("AND") ||
                    upper == QStringLiteral("OR") ||
                    upper == QStringLiteral("NOT") ||
                    upper == QStringLiteral("NEAR");
    if (op) {
      continue;
    }
    if (t.size() > 40) {
      t = t.left(40);
    }
    if (!out.contains(t)) {
      out.append(t);
    }
    if (out.size() >= 8) {
      break;
    }
  }
  return out;
}

QString buildFtsMatch(const QString& text) {
  const QStringList tokens = searchTokens(text);
  if (tokens.isEmpty()) {
    return QString();
  }
  QStringList parts;
  for (QString t : tokens) {
    t.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    parts.append(QLatin1Char('"') + t + QStringLiteral("\"*"));
  }
  return parts.join(QStringLiteral(" AND "));
}
