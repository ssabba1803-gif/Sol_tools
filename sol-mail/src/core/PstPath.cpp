#include "core/PstPath.h"

#include <QDir>
#include <QFileInfo>

namespace pstpath {

namespace {

QString stripQuotes(const QString& s) {
  QString t = s.trimmed();
  if (t.size() < 2) {
    return t;
  }
  const QChar f = t.at(0);
  const QChar l = t.at(t.size() - 1);
  if ((f == QLatin1Char('"') && l == QLatin1Char('"')) ||
      (f == QLatin1Char('\'') && l == QLatin1Char('\''))) {
    t = t.mid(1, t.size() - 2).trimmed();
  }
  return t;
}

}  // namespace

QString normalizePstPath(const QString& raw) {
  QString s = stripQuotes(raw);
  if (s.isEmpty()) {
    return QString();
  }
  s.replace(QLatin1Char('\\'), QLatin1Char('/'));
  if (s.startsWith(QLatin1String("//?/")) ||
      s.startsWith(QLatin1String("//./"))) {
    s = s.mid(4);
  }
  if (s.startsWith(QLatin1String("UNC/"), Qt::CaseInsensitive)) {
    s = QStringLiteral("//") + s.mid(4);
  }
  return QDir::cleanPath(s);
}

bool samePstPath(const QString& a, const QString& b) {
  const QString na = normalizePstPath(a);
  const QString nb = normalizePstPath(b);
  if (na.isEmpty() || nb.isEmpty()) {
    return false;
  }
  if (na.compare(nb, Qt::CaseInsensitive) == 0) {
    return true;
  }
  const QFileInfo fa(na);
  const QFileInfo fb(nb);
  if (!fa.exists() || !fb.exists()) {
    return false;
  }
  const QString ca = fa.canonicalFilePath();
  const QString cb = fb.canonicalFilePath();
  return !ca.isEmpty() && !cb.isEmpty() &&
         ca.compare(cb, Qt::CaseInsensitive) == 0;
}

}  // namespace pstpath
