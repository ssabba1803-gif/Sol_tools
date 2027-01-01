#pragma once

#include <QString>
#include <QVector>

#include "core/MailTypes.h"

class MailDatabase;
class AttachmentStore;

// Outcome of storing one fetched batch in a single transaction. The caller
// advances a sync checkpoint only when ok() is true (began + every mail
// stored + committed); failedIndexes names the mails to retry.
struct FetchedImportResult {
  int imported = 0;
  int duplicates = 0;
  int failed = 0;
  bool began = false;
  bool committed = false;
  QString error;
  QVector<int> failedIndexes;  // indexes into the input mail list
  bool ok() const { return began && committed && failed == 0; }
};

// Imports mails in one BEGIN IMMEDIATE/COMMIT transaction. Each mail keeps
// its own SAVEPOINT, so one bad mail does not discard the others, and every
// failure is counted instead of silently ignored.
FetchedImportResult importFetchedMails(MailDatabase& db, AttachmentStore& store,
                                       const QVector<RawMail>& mails,
                                       qint64 nowMs);
