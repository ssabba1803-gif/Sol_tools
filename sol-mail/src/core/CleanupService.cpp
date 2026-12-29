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

ApplyReport CleanupService::compressOne(const CleanupCandidate& c) {
  ApplyReport r;
  const BlobRow b = m_db.blob(c.sha256);
  if (b.sha256.isEmpty() || b.compressed) {
    r.message = QStringLiteral("압축 대상이 아닙니다.");
    return r;
  }
  QString newRel;
  qint64 newSize = 0;
  if (!m_store.compress(b.relPath, &newRel, &newSize)) {
    r.message = QStringLiteral("압축 효과가 없어 그대로 두었습니다.");
    return r;
  }
  m_db.updateBlobCompressed(c.sha256, newRel, newSize);
  r.freedBytes = qMax<qint64>(0, b.sizeBytes - newSize);
  m_db.setCandidateStatus(c.id, QStringLiteral("applied"));
  r.ok = true;
  r.message = QStringLiteral("압축 완료 · %1 확보")
                  .arg(textutil::humanSize(r.freedBytes));
  return r;
}

ApplyReport CleanupService::deleteMails(const CleanupCandidate& c) {
  ApplyReport r;
  if (!m_db.begin()) {
    r.message = QStringLiteral("DB 트랜잭션을 시작할 수 없어 중단했습니다.");
    return r;
  }
  int deleted = 0;
  qint64 freed = 0;
  for (qint64 id : c.mailIds) {
    const MailDetail d = m_db.getMail(id);
    if (d.row.id <= 0) {
      continue;
    }
    freed += d.row.sizeBytes;
    if (m_db.deleteMail(id)) {
      ++deleted;
    }
  }
  QStringList filesToRemove;
  for (const auto& orphan : m_db.orphanBlobs()) {
    const BlobRow b = m_db.blob(orphan.first);
    freed += b.sizeBytes;
    filesToRemove.append(orphan.second);
    m_db.deleteBlobRow(orphan.first);
  }
  m_db.setCandidateStatus(c.id, QStringLiteral("applied"));
  if (!m_db.commit()) {
    m_db.rollback();
    r.message = QStringLiteral("DB 저장에 실패해 첨부 파일을 지우지 않았습니다.");
    return r;
  }
  for (const QString& rel : filesToRemove) {
    m_store.removeFile(rel);
  }
  r.ok = deleted > 0;
  r.freedBytes = freed;
  r.message = QStringLiteral("메일 %1건 삭제 · %2 확보")
                  .arg(deleted)
                  .arg(textutil::humanSize(freed));
  return r;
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
  return deleteMails(c);
}
