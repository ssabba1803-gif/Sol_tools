#include "core/CleanupService.h"

#include <QDateTime>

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
  int deleted = 0;
  QVector<qint64> deletedIds;
  for (qint64 id : stored.mailIds) {
    if (!db.mailCleanupEligible(id)) {
      continue;
    }
    const MailDetail d = db.getMail(id);
    if (d.row.id <= 0) {
      continue;
    }
    *freed += d.row.sizeBytes;
    if (db.deleteMail(id)) {
      deletedIds.append(id);
      ++deleted;
    }
  }
  const QVector<QString> shas = db.attachmentShasForMails(deletedIds);
  for (const QString& sha : shas) {
    if (db.blobHasLinks(sha)) {
      continue;
    }
    const BlobRow b = db.blob(sha);
    db.deleteBlobRow(sha);
    filesToRemove->append(b.relPath);
  }
  return deleted;
}
