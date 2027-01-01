#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

// backed_up 표시만 갱신한다. last_backup_at 체크포인트는 BackupService가
// 스냅샷 기록이 성공한 뒤에만 따로 커밋한다.
void MailDatabase::markBackedUp(const QVector<qint64>& ids) {
  if (!m_db) {
    return;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db,
                         "UPDATE mails SET backed_up=1 "
                         "WHERE id=?1;",
                         -1, &st, nullptr) != SQLITE_OK) {
    return;
  }
  for (qint64 id : ids) {
    sqlite3_bind_int64(st, 1, id);
    sqlite3_step(st);
    sqlite3_reset(st);
  }
  sqlite3_finalize(st);
}

void MailDatabase::updateClassification(qint64 id, const Classification& c,
                                        int aiState) {
  if (!m_db) {
    return;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "UPDATE mails SET priority=?1, ai_summary=?2, project_tag=?3,"
                  " ai_state=?4 WHERE id=?5;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return;
  }
  sqlite3_bind_int(st, 1, int(c.priority));
  dbBindText(st, 2, c.summary);
  dbBindText(st, 3, c.projectTag);
  sqlite3_bind_int(st, 4, aiState);
  sqlite3_bind_int64(st, 5, id);
  sqlite3_step(st);
  sqlite3_finalize(st);
}

void MailDatabase::setAiState(qint64 id, int aiState) {
  if (!m_db) {
    return;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, "UPDATE mails SET ai_state=?1 WHERE id=?2;", -1,
                         &st, nullptr) != SQLITE_OK) {
    return;
  }
  sqlite3_bind_int(st, 1, aiState);
  sqlite3_bind_int64(st, 2, id);
  sqlite3_step(st);
  sqlite3_finalize(st);
}

void MailDatabase::setPinned(qint64 id, bool pinned) {
  if (!m_db) {
    return;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, "UPDATE mails SET pinned=?1 WHERE id=?2;", -1,
                         &st, nullptr) != SQLITE_OK) {
    return;
  }
  sqlite3_bind_int(st, 1, pinned ? 1 : 0);
  sqlite3_bind_int64(st, 2, id);
  sqlite3_step(st);
  sqlite3_finalize(st);
}
