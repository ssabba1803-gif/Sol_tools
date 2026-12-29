#pragma once

#include <QString>
#include <QVector>

#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"

namespace cleanup {

const qint64 kOldNotificationDays = 90;
const qint64 kLargeAttachmentDays = 30;
const qint64 kLargeAttachmentBytes = 5LL * 1024 * 1024;
const qint64 kDuplicateDays = 7;
const qint64 kOldVersionDays = 30;
const int kOldVersionMinCount = 3;
const int kOldVersionKeep = 2;

}  // namespace cleanup

struct ApplyReport {
  bool ok = false;
  QString message;
  qint64 freedBytes = 0;
};

// Zero automatic deletion: a weekly scan only proposes candidates; mails or
// attachments are compressed/deleted solely after the user approves an item.
class CleanupService {
 public:
  CleanupService(MailDatabase& db, AttachmentStore& store);
  QVector<CleanupCandidate> scan(qint64 nowMs);
  int scanAndStore(qint64 nowMs);
  ApplyReport apply(const CleanupCandidate& c, qint64 nowMs);
  void dismiss(qint64 candidateId);

 private:
  ApplyReport compressOne(const CleanupCandidate& c);
  ApplyReport deleteMails(const CleanupCandidate& c);
  int detachDuplicates(const CleanupCandidate& stored,
                       QStringList* filesToRemove);
  int deleteCandidateMails(const CleanupCandidate& stored, qint64* freed,
                           QStringList* filesToRemove);
  MailDatabase& m_db;
  AttachmentStore& m_store;
};
