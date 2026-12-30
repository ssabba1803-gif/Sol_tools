#include "core/PstBackupService.h"

#include <QSet>

#include "core/PstBackupJournal.h"

namespace pstbackup {

namespace {
constexpr int kProgressTick = 5;
constexpr int kJournalFlushTick = 10;
}  // namespace

void Service::notify(const QString& label, int done, int total,
                     const Report& rep) const {
  if (!m_progress) {
    return;
  }
  if (done != total && done != 1 && (done % kProgressTick) != 0) {
    return;
  }
  Progress p;
  p.label = label;
  p.done = done;
  p.total = total;
  p.copied = rep.copied;
  p.skipped = rep.skipped;
  p.failed = rep.failed;
  m_progress(p);
}

Error Service::runScope(const QString& label, const QString& subfolder,
                        const ScanResult& scan, const QString& storeId,
                        const QString& journalPath, journal::Journal* jr,
                        Report* rep, bool* canceled) {
  QString folderId;
  const Error fe = m_port->ensureFolder(storeId, subfolder, &folderId);
  if (!fe.ok()) {
    return fe;
  }
  QSet<QString> existing;
  const Error ee = m_port->scanExisting(folderId, &existing);
  if (!ee.ok()) {
    return ee;
  }
  QSet<QString> known = existing;
  known.unite(jr->keys);
  const int total = int(scan.mails.size());
  int done = 0;
  bool dirty = false;
  int unflushed = 0;
  Error fatalErr;
  for (const MailRef& mail : scan.mails) {
    if (isCanceled()) {
      *canceled = true;
      break;
    }
    ++done;
    const QString key = mailKey(mail);
    if (known.contains(key)) {
      ++rep->skipped;
      notify(label, done, total, *rep);
      continue;
    }
    const Error ce = m_port->copyMail(mail, folderId);
    const bool failed = !ce.ok();
    if (failed) {
      ++rep->failed;
      notify(label, done, total, *rep);
    }
    const bool fatal = failed && (ce.code == ErrorCode::DiskFull ||
                                  ce.code == ErrorCode::PolicyBlocked);
    if (fatal) {
      fatalErr = ce;
      break;
    }
    if (failed) {
      continue;
    }
    ++rep->copied;
    known.insert(key);
    jr->keys.insert(key);
    jr->lines.append(journal::lineFor(mail));
    dirty = true;
    ++unflushed;
    if (unflushed >= kJournalFlushTick) {
      dirty = !journal::save(journalPath, jr->lines);
      unflushed = 0;
    }
    notify(label, done, total, *rep);
  }
  bool saveFailed = false;
  if (dirty) {
    saveFailed = !journal::save(journalPath, jr->lines);
  }
  notify(label, done, total, *rep);
  if (!fatalErr.ok()) {
    return fatalErr;
  }
  if (saveFailed) {
    return makeIoError(QStringLiteral(
        "진행 기록(.solmail-index)을 저장하지 못했습니다: %1")
                           .arg(journalPath));
  }
  return pstbackup::Error();
}

}  // namespace pstbackup
