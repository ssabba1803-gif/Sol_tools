#pragma once

#include <QString>

#include <functional>

#include "core/AppSettings.h"
#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"

struct BackupReport {
  bool ok = false;
  QString error;
  int fetched = 0;
  int imported = 0;
  int duplicates = 0;
  int exportedMails = 0;
  int exportedAttachments = 0;
  int reusedAttachments = 0;
  QString snapshotPath;
  qint64 lastBackupAt = 0;
  qint64 durationMs = 0;

  QString summary() const;
};

// Incremental midnight backup: fetch new mails since last_backup_at (catch-up
// after missed nights), import into SQLite/FTS5, export every not-yet-backed-up
// mail as standard .eml + attachments/YYYY/MM/, then a VACUUM INTO snapshot.
class BackupService {
 public:
  using ProgressFn = std::function<void(const QString&)>;
  BackupService(MailDatabase& db, const AppSettings& settings,
                const QString& dataDir);
  void setProgress(ProgressFn fn) { m_progress = fn; }
  BackupReport runBackupNow(qint64 nowMs = 0);

 private:
  bool exportOne(const MailDetail& detail, const QString& backupDir,
                 BackupReport* rep);
  static QString emlFileName(const MailDetail& detail);
  MailDatabase& m_db;
  AppSettings m_settings;
  AttachmentStore m_store;
  ProgressFn m_progress;
};
