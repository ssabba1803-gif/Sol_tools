#include "core/FetchedImport.h"

#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"

namespace {

// Every mail counts as not stored (begin/commit failure rolls back the batch).
void markAllFailed(const QVector<RawMail>& mails, FetchedImportResult* res) {
  res->imported = 0;
  res->duplicates = 0;
  res->failed = int(mails.size());
  res->failedIndexes.clear();
  for (int i = 0; i < int(mails.size()); ++i) {
    res->failedIndexes.append(i);
  }
}

}  // namespace

FetchedImportResult importFetchedMails(MailDatabase& db, AttachmentStore& store,
                                       const QVector<RawMail>& mails,
                                       qint64 nowMs) {
  FetchedImportResult res;
  res.began = db.begin();
  if (!res.began) {
    res.error = db.lastError();
    markAllFailed(mails, &res);
    return res;
  }
  MailImporter imp(db, store);
  for (int i = 0; i < int(mails.size()); ++i) {
    const ImportStats st = imp.importMail(mails.at(i), nowMs);
    if (st.failed) {
      ++res.failed;
      res.failedIndexes.append(i);
      continue;
    }
    if (st.duplicate) {
      ++res.duplicates;
      continue;
    }
    ++res.imported;
  }
  res.committed = db.commit();
  if (res.committed) {
    return res;
  }
  res.error = db.lastError();
  db.rollback();
  markAllFailed(mails, &res);
  return res;
}
