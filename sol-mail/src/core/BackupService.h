#pragma once

#include <QString>
#include <QVector>

#include <functional>

#include "core/AppSettings.h"
#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/MailTypes.h"

struct BackupReport {
  bool ok = false;
  bool canceled = false;
  QString error;
  QString warning;  // partial fetch problem (mails still imported/backed up)
  int fetched = 0;
  int imported = 0;
  int duplicates = 0;
  int exportedMails = 0;
  int exportedAttachments = 0;
  int reusedAttachments = 0;
  int failed = 0;
  QString snapshotPath;
  qint64 lastBackupAt = 0;
  qint64 durationMs = 0;

  QString summary() const;
};

// Incremental midnight backup: fetch new mails since last_backup_at (catch-up
// after missed nights), import into SQLite/FTS5, export every not-yet-backed-up
// mail as standard .eml + attachments/YYYY/MM/, then a VACUUM INTO snapshot
// swapped in with one atomic replace.
class BackupService {
 public:
  using ProgressFn = std::function<void(const QString&)>;
  using CancelFn = std::function<bool()>;
  BackupService(MailDatabase& db, const AppSettings& settings,
                const QString& dataDir);
  void setProgress(ProgressFn fn) { m_progress = std::move(fn); }
  void setCanceled(CancelFn fn) { m_cancel = std::move(fn); }
  // Batch size for the pending-export loop (tests inject a small limit).
  void setExportBatchLimit(int n) { m_exportBatch = n > 0 ? n : 2000; }
  BackupReport runBackupNow(qint64 nowMs = 0);
  // Removes stale sol-mail-snapshot.sqlite.tmp-* left by a crashed run.
  static int cleanupStaleSnapshotTemps(const QString& backupDir,
                                       qint64 nowMs = 0);

 private:
  bool isCanceled() const { return m_cancel && m_cancel(); }
  bool importFetched(const QVector<RawMail>& mails, qint64 now,
                     BackupReport* rep);
  bool exportPending(const QString& backupDir, QVector<qint64>* ids,
                     BackupReport* rep);
  bool writeSnapshot(const QString& backupDir, QString* snapshotPath,
                     QString* err);
  bool commitCheckpoint(const QVector<qint64>& ids, qint64 lastBackupAt,
                        BackupReport* rep);
  bool exportOne(const MailDetail& detail, const QString& backupDir,
                 BackupReport* rep, QString* why);
  static QString emlFileName(const MailDetail& detail);
  MailDatabase& m_db;
  AppSettings m_settings;
  AttachmentStore m_store;
  ProgressFn m_progress;
  CancelFn m_cancel;
  int m_exportBatch = 2000;
};
