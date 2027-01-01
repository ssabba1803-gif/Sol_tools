#include "core/CleanupService.h"

#include "core/TextUtil.h"

namespace {

bool storedMatches(const CleanupCandidate& stored,
                   const CleanupCandidate& req, const QString& action) {
  return stored.id > 0 && stored.status == QLatin1String("pending") &&
         stored.action == action && stored.kind == req.kind;
}
}  // namespace

ApplyReport CleanupService::compressOne(const CleanupCandidate& c) {
  ApplyReport r;
  const CleanupCandidate stored = m_db.candidate(c.id);
  if (!storedMatches(stored, c, QStringLiteral("compress")) ||
      stored.sha256 != c.sha256) {
    r.message = QStringLiteral("이미 처리되었거나 후보 정보가 일치하지 않습니다.");
    return r;
  }
  const BlobRow b = m_db.blob(stored.sha256);
  if (b.sha256.isEmpty() || b.compressed) {
    r.message = QStringLiteral("압축 대상이 아닙니다.");
    return r;
  }
  QString newRel;
  qint64 newSize = 0;
  // 1) Write the .gz only; keep the original until the DB points to it.
  if (!m_store.compress(b.relPath, &newRel, &newSize, false)) {
    r.message = QStringLiteral("압축 효과가 없어 그대로 두었습니다.");
    return r;
  }
  if (!m_db.begin()) {
    m_store.removeFile(newRel);
    r.message = QStringLiteral("DB 트랜잭션을 시작할 수 없어 중단했습니다.");
    return r;
  }
  const bool blobOk =
      m_db.updateBlobCompressed(stored.sha256, newRel, newSize);
  const bool tr = blobOk && m_db.setCandidateStatusIfPending(stored.id,
                                                             "applied");
  if (!tr || !m_db.commit()) {
    m_db.rollback();
    m_store.removeFile(newRel);
    r.message = QStringLiteral(
        "DB 갱신에 실패해 원본 첨부를 지우지 않았습니다.");
    return r;
  }
  // 2) DB now points at the .gz -> 3) only now delete the original.
  m_store.removeFile(b.relPath);
  r.freedBytes = qMax<qint64>(0, b.sizeBytes - newSize);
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
  const CleanupCandidate stored = m_db.candidate(c.id);
  if (!storedMatches(stored, c, QStringLiteral("delete"))) {
    m_db.rollback();
    r.message = QStringLiteral("이미 처리되었거나 후보 정보가 일치하지 않습니다.");
    return r;
  }
  const bool dup = stored.kind == QStringLiteral("duplicate_attachment");
  int changed = 0;
  qint64 freed = 0;
  QStringList filesToRemove;
  changed = dup ? detachDuplicates(stored, &filesToRemove)
                : deleteCandidateMails(stored, &freed, &filesToRemove);
  if (dup) {
    freed = stored.bytes;
  }
  const bool tr = changed > 0 &&
      m_db.setCandidateStatusIfPending(stored.id, "applied");
  if (!tr || !m_db.commit()) {
    m_db.rollback();
    r.message = QStringLiteral("DB 저장에 실패해 첨부 파일을 지우지 않았습니다.");
    return r;
  }
  // Deleted mail bodies were zeroed by secure_delete; flush -wal too and
  // keep any incomplete-checkpoint warning in the report shown to the user.
  const bool walOk = m_db.compactAfterDelete();
  for (const QString& rel : filesToRemove) {
    m_store.removeFile(rel);
  }
  r.ok = true;
  r.freedBytes = freed;
  r.message = dup
      ? QStringLiteral("중복 첨부 링크 %1건 정리 (메일 유지) · %2 확보")
            .arg(changed).arg(textutil::humanSize(freed))
      : QStringLiteral("메일 %1건 삭제 · %2 확보")
            .arg(changed).arg(textutil::humanSize(freed));
  if (!walOk) {
    r.message += QStringLiteral(" · WAL 정리 경고: ") + m_db.lastError();
  }
  return r;
}
