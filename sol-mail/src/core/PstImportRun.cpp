#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QTemporaryDir>

#include "core/PstImportService.h"

namespace pstimport {

Report Service::run(const Request& req) {
  QElapsedTimer timer;
  timer.start();
  Report rep;
  rep.source = req.pstPath.trimmed();
  QString srcPath;
  const pstbackup::Error ve = validateRequest(req, &srcPath);
  if (!ve.ok()) {
    rep.error = ve;
    return rep;
  }
  const pstbackup::Error ready =
      m_port ? m_port->ensureReady() : pstbackup::makeNotRunningError();
  if (!ready.ok()) {
    rep.error = ready;
    return rep;
  }
  rep.stem = pstStem(srcPath);
  QTemporaryDir tmp(QDir::tempPath() + QStringLiteral("/solmail-pst-XXXXXX"));
  if (!tmp.isValid()) {
    rep.error = pstbackup::makeIoError(
        QStringLiteral("임시 폴더를 만들지 못했습니다."));
    return rep;
  }
  const QString copyPath = tmp.filePath(QFileInfo(srcPath).fileName());
  const qint64 bytes = QFileInfo(srcPath).size();
  const pstbackup::Error ce = copySource(srcPath, copyPath, bytes, &rep);
  if (!ce.ok()) {
    rep.error = ce;
    return rep;
  }
  if (rep.canceled) {
    rep.durationMs = timer.elapsed();
    return rep;
  }
  QString storeId;
  const pstbackup::Error oe = m_port->openStore(copyPath, &storeId);
  if (!oe.ok()) {
    rep.error = oe;
    return rep;
  }
  bool canceled = false;
  const QString sourceId = pstSourceId(srcPath);
  const pstbackup::Error ie =
      importFolders(storeId, rep.stem, sourceId, &rep, &canceled);
  m_port->closeStore(storeId);
  rep.canceled = canceled;
  rep.ok = ie.ok() && !canceled;
  if (!ie.ok()) {
    rep.error = ie;  // keep per-mail notes gathered during the run
  }
  rep.durationMs = timer.elapsed();
  return rep;
}

}  // namespace pstimport
