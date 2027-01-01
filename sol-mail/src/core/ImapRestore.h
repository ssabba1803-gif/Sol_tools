#pragma once

#include <QString>
#include <QStringList>

#include "core/ImapConfig.h"

class ImapClient;
class ImapRestoreJournal;

struct ImapRestoreReport {
  int uploaded = 0;
  int skipped = 0;
  int failed = 0;
  QString error;         // fatal: connect / login / journal
  QStringList failures;  // per-mail errors (first few)
  bool ok() const { return error.isEmpty() && failed == 0; }
  QString summary() const;
};

// Reverse restore: uploads local backup .eml files to the Naver INBOX with
// IMAP APPEND only. STORE/EXPUNGE/DELETE/SMTP are never used; already
// restored mails are skipped using the local journal (Message-ID/SHA-256).
class ImapRestoreService {
 public:
  ImapRestoreService(const ImapConfig& cfg, const QString& journalPath);
  ImapRestoreReport restoreFiles(const QStringList& emlFiles);

 private:
  bool processFile(ImapClient& client, const QString& path,
                   ImapRestoreJournal* journal, ImapRestoreReport* rep);
  // 0 = append, 1 = already on server (skipped), 2 = this mail failed,
  // -1 = stop the run (connection lost or journal save failed).
  int checkExisting(ImapClient& client, const QString& name,
                    const QByteArray& raw, const QString& key,
                    ImapRestoreJournal* journal, ImapRestoreReport* rep);
  static bool saveJournal(ImapRestoreJournal* journal,
                          ImapRestoreReport* rep);
  static void addFailure(ImapRestoreReport* rep, const QString& why);
  ImapConfig m_cfg;
  QString m_journalPath;
};
