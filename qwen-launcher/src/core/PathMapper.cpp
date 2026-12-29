#include "core/PathMapper.h"

#include <QStringList>

namespace paths {

bool hasParentTraversal(const QString& path) {
  QString p = path;
  p.replace(QLatin1Char('\\'), QLatin1Char('/'));
  const QStringList parts = p.split(QLatin1Char('/'), Qt::SkipEmptyParts);
  return parts.contains(QStringLiteral(".."));
}

bool validSshHost(const QString& host) {
  const QString h = host.trimmed();
  if (h.isEmpty() || h.startsWith(QLatin1Char('-'))) return false;
  if (h.startsWith(QLatin1Char('@')) || h.count(QLatin1Char('@')) > 1) {
    return false;
  }
  for (const QChar c : h) {
    const ushort u = c.unicode();
    const bool alpha = (u >= 0x61 && u <= 0x7A) || (u >= 0x41 && u <= 0x5A);
    const bool digit = (u >= 0x30 && u <= 0x39);
    const bool sym = c == QLatin1Char('.') || c == QLatin1Char('-') ||
                     c == QLatin1Char('_') || c == QLatin1Char('@') ||
                     c == QLatin1Char(':');
    if (!alpha && !digit && !sym) return false;
  }
  const int at = h.indexOf(QLatin1Char('@'));
  const QString hostPart = at >= 0 ? h.mid(at + 1) : h;
  if (hostPart.isEmpty() || hostPart.startsWith(QLatin1Char('-'))) {
    return false;
  }
  return true;
}

bool looksWindowsPath(const QString& path) {
  if (path.startsWith(QStringLiteral("\\\\"))) {
    return true;
  }
  return path.size() >= 2 && path.at(1) == QLatin1Char(':');
}

QString mapToLinux(const QString& path, const QString& mapping) {
  const QString p = path.trimmed();
  if (hasParentTraversal(p)) {
    return QString();
  }
  if (p.startsWith(QLatin1Char('/'))) {
    return p;
  }
  if (!looksWindowsPath(p) || mapping.trimmed().isEmpty()) {
    return QString();
  }
  int arrow = mapping.indexOf(QStringLiteral("->"));
  int arrowLen = 2;
  if (arrow < 0) {
    arrow = mapping.indexOf(QStringLiteral("=>"));
  }
  if (arrow < 0) {
    return QString();
  }
  QString left = mapping.left(arrow).trimmed();
  QString right = mapping.mid(arrow + arrowLen).trimmed();
  if (left.isEmpty() || right.isEmpty()) {
    return QString();
  }
  left.replace(QLatin1Char('/'), QLatin1Char('\\'));
  if (!left.endsWith(QLatin1Char('\\'))) {
    left.append(QLatin1Char('\\'));
  }
  right.replace(QLatin1Char('\\'), QLatin1Char('/'));
  if (!right.endsWith(QLatin1Char('/'))) {
    right.append(QLatin1Char('/'));
  }
  QString winPath = p;
  winPath.replace(QLatin1Char('/'), QLatin1Char('\\'));
  if (!winPath.startsWith(left, Qt::CaseInsensitive)) {
    return QString();
  }
  QString rest = winPath.mid(left.size());
  rest.replace(QLatin1Char('\\'), QLatin1Char('/'));
  while (rest.startsWith(QLatin1Char('/'))) {
    rest.remove(0, 1);
  }
  return right + rest;
}

}  // namespace paths
