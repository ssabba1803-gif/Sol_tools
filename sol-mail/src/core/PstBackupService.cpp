#include "core/PstBackupService.h"

#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QStorageInfo>
#include <QVector>
#include "core/AppPaths.h"
#include "core/PstBackupJournal.h"

namespace pstbackup {
namespace {
struct ScopeJob {
  QString scope;
  QString label;
  ScanResult scan;
};

Error validateRequest(const Request& req, QString* outPath) {
  *outPath = req.pstPath.trimmed();
  if (outPath->isEmpty()) {
    return makeBadPathError(QString());
  }
  if (!outPath->endsWith(QStringLiteral(".pst"), Qt::CaseInsensitive)) {
    *outPath += QStringLiteral(".pst");
  }
  if (!req.inbox && !req.sent) {
    return makeNoScopeError();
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

}  // namespace

QString Report::summary() const {
  if (canceled) {
    const int left = qMax(0, total - copied - skipped - failed);
    return QStringLiteral(
               "PST 백업 취소됨 — 복사 %1통 · 건너뜀 %2통 · 남은 %3통")
        .arg(copied).arg(skipped).arg(left);
  }
  if (!ok) {
    return error.text();
  }
  return QStringLiteral(
             "PST 백업 완료 — 복사 %1통 · 건너뜀 %2통 · 실패 %3통 → %4")
      .arg(copied).arg(skipped).arg(failed).arg(pstPath);
}

QString defaultPstPath() {
  const QString year =
      QDateTime::currentDateTime().toString(QStringLiteral("yyyy"));
  return QDir(apppaths::defaultBackupDir())
      .filePath(QStringLiteral("SolMail_Archive_%1.pst").arg(year));
}

Service::Service(std::unique_ptr<PstPort> port) : m_port(std::move(port)) {}

Report Service::run(const Request& req) {
  QElapsedTimer timer;
  timer.start();
  Report rep;
  const Error ve = validateRequest(req, &rep.pstPath);
  if (!ve.ok()) {
    rep.error = ve;
    return rep;
  }
  const Error ready = m_port ? m_port->ensureReady() : makeNotRunningError();
  if (!ready.ok()) {
    rep.error = ready;
    return rep;
  }
  const QString dir = QFileInfo(rep.pstPath).absolutePath();
  const bool scopes[2] = {req.inbox, req.sent};
  const QString names[2] = {QStringLiteral("inbox"), QStringLiteral("sent")};
  const QString labels[2] = {QStringLiteral("받은편지함"),
                             QStringLiteral("보낸편지함")};
  QVector<ScopeJob> jobs;
  qint64 bytes = 0;
  for (int i = 0; i < 2; ++i) {
    if (!scopes[i]) {
      continue;
    }
    ScopeJob job;
    job.scope = names[i];
    job.label = labels[i];
    const Error se = m_port->scanSource(job.scope, &job.scan);
    if (!se.ok()) {
      rep.error = se;
      return rep;
    }
    bytes += job.scan.totalBytes;
    rep.total += int(job.scan.mails.size());
    jobs.append(job);
  }
  const qint64 avail =
      m_free ? m_free(dir) : QStorageInfo(dir).bytesAvailable();
  const qint64 need = requiredBytes(bytes);
  if (avail >= 0 && avail < need) {
    rep.error = makeDiskFullError(need, avail);
    return rep;
  }
  QString storeId;
  const Error oe = m_port->openStore(rep.pstPath, &storeId);
  if (!oe.ok()) {
    rep.error = oe;
    return rep;
  }
  const QString jpath = m_journalOverride.isEmpty()
                            ? journal::pathFor(rep.pstPath)
                            : m_journalOverride;
  journal::Journal jr = journal::load(jpath);
  bool canceled = false;
  Error abortErr;
  for (const ScopeJob& job : jobs) {
    if (isCanceled()) {
      canceled = true;
      break;
    }
    const Error se = runScope(job.label, job.label, job.scan, storeId, jpath,
                              &jr, &rep, &canceled);
    if (!se.ok()) {
      abortErr = se;
      break;
    }
    if (canceled) {
      break;
    }
  }  m_port->closeStore(storeId, req.keepMounted);
  rep.canceled = canceled;
  rep.ok = abortErr.ok() && !canceled;
  rep.error = abortErr;
  rep.durationMs = timer.elapsed();
  return rep;
}

}  // namespace pstbackup
