#include "core/CleanupService.h"

#include <QDateTime>
#include <QFileInfo>

#include "core/TextUtil.h"

CleanupService::CleanupService(MailDatabase& db, AttachmentStore& store)
    : m_db(db), m_store(store) {}

int CleanupService::scanAndStore(qint64 nowMs) {
  const qint64 now = nowMs > 0 ? nowMs : QDateTime::currentMSecsSinceEpoch();
  const QVector<CleanupCandidate> cands = scan(now);
  m_db.replacePendingCandidates(cands, now);
  m_db.setMeta(QStringLiteral("last_cleanup_scan_at"), QString::number(now));
  return int(cands.size());
}

void CleanupService::dismiss(qint64 candidateId) {
  m_db.setCandidateStatus(candidateId, QStringLiteral("dismissed"));
}

ApplyReport CleanupService::apply(const CleanupCandidate& c, qint64 nowMs) {
  Q_UNUSED(nowMs);
  if (c.id <= 0) {
    ApplyReport r;
    r.message = QStringLiteral("알 수 없는 후보입니다.");
    return r;
  }
  if (c.action == QStringLiteral("compress")) {
    return compressOne(c);
  }
  if (c.action == QStringLiteral("delete")) {
    return deleteMails(c);
  }
  ApplyReport r;
  r.message = QStringLiteral("알 수 없는 작업(action)이라 실행하지 않았습니다.");
  return r;
}

// Duplicate attachments: only detach the attachment link from the older
// mails (never delete the whole mail). Returns number of links detached.
int CleanupService::detachDuplicates(const CleanupCandidate& stored,
                                     QStringList* filesToRemove) {
  MailDatabase& db = m_db;
  int detached = 0;
  for (qint64 id : stored.mailIds) {
    if (!db.mailCleanupEligible(id)) {
      continue;
    }
    if (db.detachAttachment(id, stored.sha256)) {
      ++detached;
    }
  }
  if (!stored.sha256.isEmpty() && !db.blobHasLinks(stored.sha256)) {
    const BlobRow b = db.blob(stored.sha256);
    db.deleteBlobRow(stored.sha256);
    filesToRemove->append(b.relPath);
  }
  return detached;
}

// Mail deletion: only the candidate's own mails (pinned=0, backed_up=1) are
// deleted, and only blobs that were linked to those mails can be removed.
int CleanupService::deleteCandidateMails(const CleanupCandidate& stored,
                                         qint64* freed,
                                         QStringList* filesToRemove) {
  MailDatabase& db = m_db;
  QVector<qint64> ids;
  QVector<qint64> mailSizes;
  for (qint64 id : stored.mailIds) {
    if (!db.mailCleanupEligible(id)) {
      continue;
    }
    const MailDetail d = db.getMail(id);
    if (d.row.id <= 0) {
      continue;
    }
    ids.append(id);
    mailSizes.append(d.row.sizeBytes);
  }
  // deleteMail() also deletes mail_attachments rows, so the blob hashes
  // must be collected first or orphaned blobs/files are never freed.
  const QVector<QString> shas = db.attachmentShasForMails(ids);
  int deleted = 0;
  for (int i = 0; i < ids.size(); ++i) {
    if (!db.deleteMail(ids.at(i))) {
      continue;
    }
    ++deleted;
    *freed += mailSizes.at(i);
  }
  for (const QString& sha : shas) {
    if (db.blobHasLinks(sha)) {
      continue;
    }
    const BlobRow b = db.blob(sha);
    if (b.sha256.isEmpty()) {
      continue;
    }
    // Only bytes actually removed from the attachment store are freed.
    if (QFileInfo::exists(m_store.absolutePath(b.relPath))) {
      *freed += b.sizeBytes;
    }
    db.deleteBlobRow(sha);
    filesToRemove->append(b.relPath);
  }
  return deleted;
}
