#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

bool MailDatabase::insertBlob(const QString& sha, const QString& relPath,
                              qint64 origSize, qint64 now) {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q =
      "INSERT OR IGNORE INTO blobs(sha256, rel_path, size_bytes, orig_size, "
      "compressed, created_at) VALUES(?1,?2,?3,?4,0,?5);";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  dbBindText(st, 1, sha);
  dbBindText(st, 2, relPath);
  sqlite3_bind_int64(st, 3, origSize);
  sqlite3_bind_int64(st, 4, origSize);
  sqlite3_bind_int64(st, 5, now);
  const bool ok = sqlite3_step(st) == SQLITE_DONE;
  sqlite3_finalize(st);
  return ok;
}

bool MailDatabase::updateBlobCompressed(const QString& sha,
                                        const QString& newRel,
                                        qint64 newSize) {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q =
      "UPDATE blobs SET rel_path=?1, size_bytes=?2, compressed=1 "
      "WHERE sha256=?3;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  dbBindText(st, 1, newRel);
  sqlite3_bind_int64(st, 2, newSize);
  dbBindText(st, 3, sha);
  const bool ok = sqlite3_step(st) == SQLITE_DONE;
  sqlite3_finalize(st);
  return ok;
}

void MailDatabase::deleteBlobRow(const QString& sha) {
  if (!m_db) {
    return;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, "DELETE FROM blobs WHERE sha256=?1;", -1, &st,
                         nullptr) != SQLITE_OK) {
    return;
  }
  dbBindText(st, 1, sha);
  sqlite3_step(st);
  sqlite3_finalize(st);
}

bool MailDatabase::insertMailAttachment(qint64 mailId, const QString& sha,
                                        const RawAttachment& a) {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q =
      "INSERT INTO mail_attachments(mail_id, blob_sha, name, mime, size_bytes, "
      "content_id, inline_disp) VALUES(?1,?2,?3,?4,?5,?6,?7);";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_int64(st, 1, mailId);
  dbBindText(st, 2, sha);
  dbBindText(st, 3, a.name);
  dbBindText(st, 4, a.mime);
  sqlite3_bind_int64(st, 5, a.data.size());
  dbBindText(st, 6, a.contentId);
  sqlite3_bind_int(st, 7, a.inlineDisp ? 1 : 0);
  const bool ok = sqlite3_step(st) == SQLITE_DONE;
  sqlite3_finalize(st);
  return ok;
}
