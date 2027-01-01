#include "core/PstImportPort.h"

#include <QFileInfo>

#include "core/PstPath.h"
#include "core/Sha256.h"

namespace pstimport {

QString Progress::text() const {
  if (foldersTotal <= 0) {
    return QStringLiteral("%1 가져오는 중… %2통 (건너뜀 %3)")
        .arg(label)
        .arg(imported)
        .arg(skipped);
  }
  return QStringLiteral("%1 가져오는 중… %2 / %3 폴더 · %4통 (건너뜀 %5)")
      .arg(label)
      .arg(foldersDone)
      .arg(foldersTotal)
      .arg(imported)
      .arg(skipped);
}

QString pstStem(const QString& pstPath) {
  QString stem = QFileInfo(pstPath).completeBaseName().trimmed();
  if (stem.isEmpty()) {
    stem = QStringLiteral("PST");
  }
  stem.replace(QLatin1Char('/'), QLatin1Char('_'));
  stem.replace(QLatin1Char('\\'), QLatin1Char('_'));
  return stem;
}

QString storeFolder(const QString& stem, const QString& pstFolderPath) {
  QString path = pstFolderPath.trimmed();
  path.replace(QLatin1Char('\\'), QLatin1Char('/'));
  while (path.startsWith(QLatin1Char('/'))) {
    path.remove(0, 1);
  }
  while (path.endsWith(QLatin1Char('/'))) {
    path.chop(1);
  }
  const QString root = QStringLiteral("PST/") + stem;
  return path.isEmpty() ? root : root + QLatin1Char('/') + path;
}

bool isPstFolder(const QString& folder) {
  return folder.startsWith(QStringLiteral("PST/"), Qt::CaseInsensitive);
}

QString pstSourceId(const QString& pstPath) {
  const QString norm = pstpath::normalizePstPath(pstPath).toLower();
  return sha256util::sha256Hex(norm.toUtf8()).left(16);
}

QString pstSourceKey(const QString& pstPath, const QString& entryId) {
  return QStringLiteral("pst:") + pstSourceId(pstPath) + QLatin1Char(':') +
         entryId;
}

}  // namespace pstimport
