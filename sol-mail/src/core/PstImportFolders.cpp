#include <QDateTime>

#include "core/MailImporter.h"
#include "core/PstImportService.h"

namespace pstimport {

namespace {
constexpr int kProgressTick = 5;

bool shouldReport(int done, int total) {
  return done == total || done == 1 || (done % kProgressTick) == 0;
}

void fillMail(const QString& keyPrefix, const QString& stem,
              const QString& folderPath, MailRef ref, RawMail* out) {
  out->sourceKey = keyPrefix + ref.entryId;
  out->entryId = ref.entryId;
  out->folder = storeFolder(stem, folderPath);
  out->sentAt = ref.receivedMs;
}

// Appends a short "skipped/failed" note so the summary stays actionable.
pstbackup::Error noteFailure(Report* rep, const pstbackup::Error& e) {
  ++rep->failed;
  if (rep->failed == 1) {
    rep->error = e;
  }
  return pstbackup::Error();
}

}  // namespace

pstbackup::Error Service::importFolders(const QString& storeId,
                                        const QString& stem,
                                        const QString& sourceId, Report* rep,
                                        bool* canceled) {
  const QString keyPrefix =
      QStringLiteral("pst:") + sourceId + QLatin1Char(':');
  // Rows imported before the path-hash key still use pst:<stem>:<EntryID>;
  // recognize (and migrate) them so an upgrade never duplicates mails.
  const LegacyCheck legacy = legacyCheck(m_db, stem, sourceId);
  if (legacy.ambiguous) {
    rep->legacyAmbiguous = true;
  }
  QVector<FolderInfo> folders;
  bool truncated = false;
  const pstbackup::Error le =
      m_port->listFolders(storeId, &folders, &truncated);
  if (!le.ok()) {
    return le;
  }
  rep->truncated = truncated;
  rep->folders = int(folders.size());
  const int total = int(folders.size());
  int done = 0;
  pstbackup::Error fatalErr;
  for (const FolderInfo& folder : folders) {
    if (isCanceled()) {
      *canceled = true;
      return pstbackup::Error();
    }
    QVector<MailRef> mails;
    const pstbackup::Error se = m_port->readMails(storeId, folder.path, &mails);
    ++done;
    if (!se.ok()) {
      noteFailure(rep, se);
      Progress p;
      p.label = folder.path;
      p.foldersDone = done;
      p.foldersTotal = total;
      p.imported = rep->imported;
      p.skipped = rep->skipped;
      p.failed = rep->failed;
      notify(p);
      continue;
    }
    MailImporter imp(m_db, m_store);
    m_db.begin();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    int seen = 0;
    for (const MailRef& ref : mails) {
      if (isCanceled()) {
        *canceled = true;
        break;
      }
      ++seen;
      RawMail raw;
      fillMail(keyPrefix, stem, folder.path, ref, &raw);
      if (m_db.hasSourceKey(raw.sourceKey)) {
        ++rep->skipped;
      } else if (skipOrMigrateLegacy(m_db, legacy, stem, raw.sourceKey,
                                     ref.entryId)) {
        ++rep->skipped;
      } else {
        const pstbackup::Error re = m_port->readMail(storeId, ref, &raw);
        if (re.ok() && imp.importMail(raw, now).mailId > 0) {
          ++rep->imported;
        } else {
          noteFailure(rep,
                      re.ok() ? pstbackup::makeIoError(
                                    QStringLiteral("로컬 DB에 저장하지 "
                                                   "못했습니다: %1")
                                        .arg(raw.subject))
                              : re);
        }
      }
      if (shouldReport(seen, int(mails.size()))) {
        Progress p;
        p.label = folder.path;
        p.foldersDone = done - 1;
        p.foldersTotal = total;
        p.imported = rep->imported;
        p.skipped = rep->skipped;
        p.failed = rep->failed;
        notify(p);
      }
    }
    if (*canceled) {
      m_db.rollback();
      return pstbackup::Error();
    }
    if (!m_db.commit()) {
      fatalErr = pstbackup::makeIoError(
          QStringLiteral("로컬 DB에 PST 메일을 저장하지 못했습니다."));
      return fatalErr;
    }
  }
  return pstbackup::Error();
}

}  // namespace pstimport
