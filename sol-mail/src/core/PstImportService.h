#pragma once

#include <QString>
#include <QVector>

#include <functional>
#include <memory>

#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/PstImportPort.h"
#include "core/PstTypes.h"

namespace pstimport {

struct Request {
  QString pstPath;  // existing .pst to read (never modified)
};

struct Report {
  bool ok = false;
  bool canceled = false;
  bool truncated = false;  // folder cap reached: later folders were skipped
  bool legacyAmbiguous = false;  // old basename keys left unmigrated (2 PSTs)
  int imported = 0;
  int skipped = 0;
  int failed = 0;
  int folders = 0;
  QString source;      // original .pst path shown to the user
  QString stem;        // sidebar PST group name
  pstbackup::Error error;
  qint64 durationMs = 0;

  // ok, but some mails failed or the folder cap cut the listing short.
  bool partial() const { return ok && (failed > 0 || truncated); }
  QString summary() const;
  // Multi-line detail for a partial import (failure reason, folder cap);
  // empty for a clean run.
  QString warning() const;
};

// Validation + path resolution; no COM and no file copy yet.
pstbackup::Error validateRequest(const Request& req, QString* outPath);
qint64 requiredBytes(qint64 pstBytes);

// "PST 불러오기": copies the .pst to a temp folder (original untouched),
// opens the copy through Classic Outlook COM, then imports every folder into
// the local SQLite cache. Cancel between mails; already-imported mails are
// skipped by their stable source key.
class Service {
 public:
  using ProgressFn = std::function<void(const Progress&)>;
  using CancelFn = std::function<bool()>;

  Service(MailDatabase& db, AttachmentStore& store,
          std::shared_ptr<PstReadPort> port);
  void setProgress(ProgressFn fn) { m_progress = std::move(fn); }
  void setCanceled(CancelFn fn) { m_cancel = std::move(fn); }
  Report run(const Request& req);

 private:
  bool isCanceled() const { return m_cancel && m_cancel(); }
  void notify(const Progress& p) const;
  pstbackup::Error copySource(const QString& src, const QString& dst,
                              qint64 totalBytes, Report* rep);
  pstbackup::Error importFolders(const QString& storeId, const QString& stem,
                                 const QString& sourceId, Report* rep,
                                 bool* canceled);

  MailDatabase& m_db;
  AttachmentStore& m_store;
  std::shared_ptr<PstReadPort> m_port;
  ProgressFn m_progress;
  CancelFn m_cancel;
};

}  // namespace pstimport
