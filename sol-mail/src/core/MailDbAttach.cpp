#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

bool MailDatabase::blobExists(const QString& sha) const {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, "SELECT 1 FROM blobs WHERE sha256=?1;", -1,
                         &st, nullptr) != SQLITE_OK) {
    return false;
  }
  dbBindText(st, 1, sha);
  const bool found = sqlite3_step(st) == SQLITE_ROW;
  sqlite3_finalize(st);
  return found;
}

BlobRow MailDatabase::blob(const QString& sha) const {
  BlobRow b;
  if (!m_db) {
    return b;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "SELECT sha256, rel_path, size_bytes, orig_size, compressed "
                  "FROM blobs WHERE sha256=?1;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return b;
  }
  dbBindText(st, 1, sha);
  if (sqlite3_step(st) == SQLITE_ROW) {
    b.sha256 = dbColText(st, 0);
    b.relPath = dbColText(st, 1);
    b.sizeBytes = sqlite3_column_int64(st, 2);
    b.origSize = sqlite3_column_int64(st, 3);
    b.compressed = sqlite3_column_int(st, 4) != 0;
  }
  sqlite3_finalize(st);
  return b;
}

QVector<AttachmentRow> MailDatabase::attachmentsFor(qint64 mailId) const {
  QVector<AttachmentRow> out;
  if (!m_db) {
    return out;
  }
  const char* q =
      "SELECT a.id, a.mail_id, a.blob_sha, a.name, a.mime, a.size_bytes, "
      "COALESCE(b.rel_path,''), a.content_id, a.inline_disp, "
      "COALESCE(b.compressed,0) FROM mail_attachments a "
      "LEFT JOIN blobs b ON b.sha256=a.blob_sha "
      "WHERE a.mail_id=?1 ORDER BY a.id;";
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  sqlite3_bind_int64(st, 1, mailId);
  while (sqlite3_step(st) == SQLITE_ROW) {
    AttachmentRow a;
    a.id = sqlite3_column_int64(st, 0);
    a.mailId = sqlite3_column_int64(st, 1);
    a.sha256 = dbColText(st, 2);
    a.name = dbColText(st, 3);
    a.mime = dbColText(st, 4);
    a.sizeBytes = sqlite3_column_int64(st, 5);
    a.relPath = dbColText(st, 6);
    a.contentId = dbColText(st, 7);
    a.isInline = sqlite3_column_int(st, 8) != 0;
    a.compressed = sqlite3_column_int(st, 9) != 0;
    out.append(a);
  }
  sqlite3_finalize(st);
  return out;
}

QVector<QPair<QString, QString>> MailDatabase::orphanBlobs() const {
  QVector<QPair<QString, QString>> out;
  if (!m_db) {
    return out;
  }
  const char* q =
      "SELECT b.sha256, b.rel_path FROM blobs b WHERE NOT EXISTS "
      "(SELECT 1 FROM mail_attachments a WHERE a.blob_sha=b.sha256);";
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  while (sqlite3_step(st) == SQLITE_ROW) {
    out.append(qMakePair(dbColText(st, 0), dbColText(st, 1)));
  }
  sqlite3_finalize(st);
  return out;
}
