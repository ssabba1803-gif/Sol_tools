#include "core/PstBackupService.h"

#include <QDir>
#include <QFileInfo>

namespace pstbackup {

Error validateRequest(const Request& req, QString* outPath) {
  *outPath = req.pstPath.trimmed();
  if (outPath->isEmpty() || outPath->contains(QChar(0))) {
    return makeBadPathError(QString());
  }
  if (!outPath->endsWith(QStringLiteral(".pst"), Qt::CaseInsensitive)) {
    *outPath += QStringLiteral(".pst");
  }
  *outPath = QFileInfo(*outPath).absoluteFilePath();
  if (!req.inbox && !req.sent) {
    return makeNoScopeError();
  }
  if (QFileInfo(*outPath).isDir()) {
    return makeBadPathError(*outPath);
  }
  const QString dir = QFileInfo(*outPath).absolutePath();
  if (!QDir().mkpath(dir)) {
    return makeBadPathError(dir);
  }
  if (!QFileInfo(dir).isWritable()) {
    return makePolicyError(QStringLiteral("폴더에 쓰기 권한이 없습니다"));
  }
  return Error();
}

qint64 requiredBytes(qint64 totalBytes) {
  return totalBytes + qMax<qint64>(totalBytes / 10, 1024 * 1024);
}

}  // namespace pstbackup
