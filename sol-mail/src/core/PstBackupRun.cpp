#include "core/PstBackupService.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QSet>
#include <QStorageInfo>
#include <QVector>

#include "core/PstBackupJournal.h"

namespace pstbackup {
namespace {

struct ScopeJob {
  QString scope;
  QString label;
  ScanResult scan;
  QString folderId;
  QSet<QString> existing;
};

// A leftover journal can only be trusted when it belongs to this PST. When
// openStore() had to create a new empty PST, the old .solmail-index is for
// a previous file: discard it instead of skipping every mail as copied.
bool prepareJournal(const QString& path, bool created,
                    journal::Journal* jr) {
  *jr = journal::load(path);
  if (!created) {
    return true;
  }
  *jr = journal::Journal();
  return journal::save(path, QStringList());
}

}  // namespace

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
  const QString jpath = m_journalOverride.isEmpty()
                            ? journal::pathFor(rep.pstPath)
                            : m_journalOverride;
  // Wipe a stale sidecar BEFORE a brand-new PST can be created: a crash
  // between openStore and the reset below must not leave an old journal.
  if (m_port->willCreateStore(rep.pstPath) &&
      !journal::save(jpath, QStringList())) {
    rep.error = makeIoError(
        QStringLiteral("진행 기록(.solmail-index)을 초기화하지 못했습니다: %1")
            .arg(jpath));
    return rep;
  }
  QString storeId;
  const Error oe = m_port->openStore(rep.pstPath, &storeId);
  if (!oe.ok()) {
    rep.error = oe;
    return rep;
  }
  Error abortErr;
  for (ScopeJob& job : jobs) {
    if (!abortErr.ok()) {
      break;
    }
    const Error fe = m_port->ensureFolder(storeId, job.label, &job.folderId);
    if (!fe.ok()) {
      abortErr = fe;
      break;
    }
    const Error ee = m_port->scanExisting(job.folderId, &job.existing);
    if (!ee.ok()) {
      abortErr = ee;
      break;
    }
  }
  journal::Journal jr;
  if (abortErr.ok() &&
      !prepareJournal(jpath, m_port->storeWasCreated(), &jr)) {
    abortErr = makeIoError(QStringLiteral(
        "진행 기록(.solmail-index)을 초기화하지 못했습니다: %1")
                               .arg(jpath));
  }
  bool canceled = false;
  for (const ScopeJob& job : jobs) {
    if (!abortErr.ok()) {
      break;
    }
    if (isCanceled()) {
      canceled = true;
      break;
    }
    const Error se =
        runScope(job.label, job.folderId, job.existing, job.scan, jpath, &jr,
                 &rep, &canceled);
    if (!se.ok()) {
      abortErr = se;
      break;
    }
    if (canceled) {
      break;
    }
  }
  m_port->closeStore(storeId, req.keepMounted);
  rep.canceled = canceled;
  rep.ok = abortErr.ok() && !canceled;
  rep.error = abortErr;
  rep.durationMs = timer.elapsed();
  return rep;
}

}  // namespace pstbackup
