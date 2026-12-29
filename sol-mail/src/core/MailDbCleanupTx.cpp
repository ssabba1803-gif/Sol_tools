#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

bool MailDatabase::setCandidateStatusIfPending(qint64 id,
                                               const QString& status) {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "UPDATE cleanup_candidates SET status=?1 "
                  "WHERE id=?2 AND status='pending';";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  dbBindText(st, 1, status);
  sqlite3_bind_int64(st, 2, id);
  const bool ok = sqlite3_step(st) == SQLITE_DONE &&
                  sqlite3_changes(m_db) > 0;
  sqlite3_finalize(st);
  return ok;
}

bool MailDatabase::mailCleanupEligible(qint64 id) const {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "SELECT 1 FROM mails WHERE id=?1 AND pinned=0 "
                  "AND backed_up=1;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_int64(st, 1, id);
  const bool ok = sqlite3_step(st) == SQLITE_ROW;
  sqlite3_finalize(st);
  return ok;
}

QVector<QString> MailDatabase::attachmentShasForMails(
    const QVector<qint64>& ids) const {
  QVector<QString> out;
  if (!m_db) {
    return out;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "SELECT DISTINCT blob_sha FROM mail_attachments "
                  "WHERE mail_id=?1;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  for (qint64 id : ids) {
    sqlite3_bind_int64(st, 1, id);
    while (sqlite3_step(st) == SQLITE_ROW) {
      const QString sha = dbColText(st, 0);
      if (!sha.isEmpty() && !out.contains(sha)) {
        out.append(sha);
      }
    }
    sqlite3_reset(st);
  }
  sqlite3_finalize(st);
  return out;
}

bool MailDatabase::blobHasLinks(const QString& sha) const {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "SELECT 1 FROM mail_attachments WHERE blob_sha=?1 LIMIT 1;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  dbBindText(st, 1, sha);
  const bool ok = sqlite3_step(st) == SQLITE_ROW;
  sqlite3_finalize(st);
  return ok;
}

bool MailDatabase::detachAttachment(qint64 mailId, const QString& sha) {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "DELETE FROM mail_attachments WHERE mail_id=?1 "
                  "AND blob_sha=?2;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_int64(st, 1, mailId);
  dbBindText(st, 2, sha);
  const bool ok = sqlite3_step(st) == SQLITE_DONE &&
                  sqlite3_changes(m_db) > 0;
  sqlite3_finalize(st);
  return ok;
}
