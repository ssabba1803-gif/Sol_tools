#include "core/BackupService.h"

#include "core/MailImporter.h"

bool BackupService::importFetched(const QVector<RawMail>& mails, qint64 now,
                                  BackupReport* rep) {
  MailImporter importer(m_db, m_store);
  int done = 0;
  for (const RawMail& raw : mails) {
    if (isCanceled()) {
      rep->canceled = true;
      return false;
    }
    ++done;
    if (m_progress && (done % 25 == 0 || done == mails.size())) {
      m_progress(QStringLiteral("백업 중… %1 / %2통")
                     .arg(done)
                     .arg(mails.size()));
    }
    const ImportStats st = importer.importMail(raw, now);
    if (st.duplicate) {
      ++rep->duplicates;
      continue;
    }
    if (st.failed) {
      ++rep->failed;
      continue;
    }
    if (st.mailId > 0) {
      ++rep->imported;
    }
  }
  return true;
}
