#pragma once

#include <QString>

#include <functional>
#include <memory>

#include "core/PstBackupJournal.h"
#include "core/PstPort.h"
#include "core/PstTypes.h"

namespace pstbackup {

struct Request {
  QString pstPath;
  bool inbox = true;
  bool sent = false;
  bool keepMounted = true;
};

struct Report {
  bool ok = false;
  bool canceled = false;
  int copied = 0;
  int skipped = 0;
  int failed = 0;
  int total = 0;
  QString pstPath;
  Error error;
  qint64 durationMs = 0;

  QString summary() const;
};

// Default suggestion: <기본 백업 폴더>/SolMail_Archive_YYYY.pst
QString defaultPstPath();

// Request validation + final path resolution (adds .pst, creates folder).
Error validateRequest(const Request& req, QString* outPath);
qint64 requiredBytes(qint64 totalBytes);

// Non-deleting .pst export: copies each source mail into a Unicode PST
// store (Classic Outlook COM AddStoreEx + MailItem.Copy + Move), skipping
// mails already copied (journal + destination key scan) and honoring
// cancellation between mails.
class Service {
 public:
  using ProgressFn = std::function<void(const Progress&)>;
  using CancelFn = std::function<bool()>;
  using FreeBytesFn = std::function<qint64(const QString& dir)>;

  explicit Service(std::unique_ptr<PstPort> port);
  void setProgress(ProgressFn fn) { m_progress = std::move(fn); }
  void setCanceled(CancelFn fn) { m_cancel = std::move(fn); }
  void setFreeBytes(FreeBytesFn fn) { m_free = std::move(fn); }
  void setJournalPath(const QString& path) { m_journalOverride = path; }
  Report run(const Request& req);

 private:
  bool isCanceled() const { return m_cancel && m_cancel(); }
  void notify(const QString& label, int done, int total,
              const Report& rep) const;
  Error runScope(const QString& label, const QString& folderId,
                 const QSet<QString>& existing, const ScanResult& scan,
                 const QString& journalPath, journal::Journal* jr,
                 Report* rep, bool* canceled);

  std::unique_ptr<PstPort> m_port;
  ProgressFn m_progress;
  CancelFn m_cancel;
  FreeBytesFn m_free;
  QString m_journalOverride;
};

}  // namespace pstbackup
