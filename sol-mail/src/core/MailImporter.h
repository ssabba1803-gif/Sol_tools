#pragma once

#include <QString>

#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/MailTypes.h"

struct ImportStats {
  qint64 mailId = -1;
  bool duplicate = false;
  bool failed = false;  // rolled back: source key not recorded, retried later
  int newBlobs = 0;
  int reusedBlobs = 0;
};

// Inserts one parsed mail into the cache, extracts attachments into
// attachments/YYYY/MM/ with SHA-256 dedupe and refreshes the FTS5 index.
class MailImporter {
 public:
  MailImporter(MailDatabase& db, AttachmentStore& store);
  ImportStats importMail(const RawMail& raw, qint64 nowMs);

 private:
  MailDatabase& m_db;
  AttachmentStore& m_store;
};
