#include "core/PathMapper.h"

namespace paths {

bool looksWindowsPath(const QString& path) {
  if (path.startsWith(QStringLiteral("\\\\"))) {
    return true;
  }
  return path.size() >= 2 && path.at(1) == QLatin1Char(':');
}

QString mapToLinux(const QString& path, const QString& mapping) {
  const QString p = path.trimmed();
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
