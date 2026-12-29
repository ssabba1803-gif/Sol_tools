#include "agent/AgentGuard.h"

#include <QDir>
#include <QFileInfo>

namespace guard {

namespace {

Qt::CaseSensitivity pathCase() {
#ifdef Q_OS_WIN
  return Qt::CaseInsensitive;
#else
  return Qt::CaseSensitive;
#endif
}

QString fail(const QString& msg, QString* error) {
  if (error) {
    *error = msg;
  }
  return QString();
}

QString linkTarget(const QFileInfo& fi) {
  QString target = fi.symLinkTarget();
  if (target.isEmpty()) return QString();
  if (QDir::isRelativePath(target)) {
    target = QDir(fi.absolutePath()).filePath(target);
  }
  return QDir::cleanPath(target);
}

// Follows a (possibly broken) symlink chain to the final target path so a
// dangling link cannot hide an escape outside the workspace root.
QString resolveBrokenLinks(const QFileInfo& fi) {
  QString cur = fi.absoluteFilePath();
  for (int i = 0; i < 8; ++i) {
    const QFileInfo ci(cur);
    if (!ci.isSymLink()) return QDir::cleanPath(cur);
    const QString next = linkTarget(ci);
    if (next.isEmpty()) return QString();
    cur = next;
  }
  return QDir::cleanPath(cur);
}

}  // namespace

bool withinRoot(const QString& root, const QString& path) {
  QString r = QDir::cleanPath(root);
  const QString p = QDir::cleanPath(path);
  if (p.compare(r, pathCase()) == 0) {
    return true;
  }
  if (!r.endsWith(QLatin1Char('/'))) {
    r += QLatin1Char('/');
  }
  return p.startsWith(r, pathCase());
}

QString resolvePath(const QString& root, const QString& requested,
                    QString* error) {
  if (root.trimmed().isEmpty()) {
    return fail(QStringLiteral("작업 폴더가 설정되지 않았습니다. ⚙ 실행 "
                               "모드에서 작업 폴더를 지정하세요."),
                error);
  }
  const QString rootAbs = QDir::cleanPath(QDir(root).absolutePath());
  if (requested.contains(QChar(0))) {
    return fail(QStringLiteral("경로에 허용되지 않는 문자가 있습니다."), error);
  }
  const QString req = requested.trimmed();
  const QString raw =
      req.isEmpty() ? rootAbs : QDir(rootAbs).filePath(req);
  const QString clean = QDir::cleanPath(raw);
  if (!withinRoot(rootAbs, clean)) {
    return fail(QStringLiteral(
                    "작업 폴더 밖의 경로는 접근할 수 없습니다: %1").arg(req),
                error);
  }
  // Stop at the nearest existing path OR a (possibly broken) symlink so
  // dangling links and their parent components are inspected too.
  QString probe = clean;
  while (!probe.isEmpty() && !QFileInfo::exists(probe) &&
         !QFileInfo(probe).isSymLink()) {
    const QString up = QFileInfo(probe).absolutePath();
    probe = (up == probe) ? QString() : up;
  }
  if (!probe.isEmpty() && !withinRoot(rootAbs, probe)) {
    return fail(QStringLiteral(
                    "작업 폴더 밖의 경로는 접근할 수 없습니다: %1").arg(req),
                error);
  }
  const QString canonRoot = QFileInfo(rootAbs).canonicalFilePath();
  QString canon;
  const QFileInfo probeInfo(probe);
  if (!probe.isEmpty()) {
    canon = probeInfo.canonicalFilePath();
  }
  if (!probe.isEmpty() && canon.isEmpty()) {
    canon = resolveBrokenLinks(probeInfo);
  }
  const bool badLink = !canonRoot.isEmpty() && !canon.isEmpty() &&
                       !withinRoot(canonRoot, canon);
  if (badLink) {
    return fail(QStringLiteral(
                    "작업 폴더 밖을 가리키는 링크는 열 수 없습니다: %1")
                    .arg(req),
                error);
  }
  return clean;
}

}  // namespace guard
