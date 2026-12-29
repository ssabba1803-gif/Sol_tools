#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

namespace {

QVector<MailRow> mailsForBlob(sqlite3* db, const QString& sha) {
  QVector<MailRow> out;
  const QString sql =
      QStringLiteral("SELECT %1 FROM mails m JOIN mail_attachments a ON "
                     "a.mail_id=m.id WHERE a.blob_sha=?1 AND m.pinned=0 "
                     "AND m.backed_up=1 GROUP BY m.id "
                     "ORDER BY m.sent_at DESC, m.id DESC;")
          .arg(QString::fromLatin1(kMailSelectCols));
  sqlite3_stmt* st = nullptr;
  const QByteArray q = sql.toUtf8();
  if (sqlite3_prepare_v2(db, q.constData(), -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  dbBindText(st, 1, sha);
  while (sqlite3_step(st) == SQLITE_ROW) {
    out.append(mailRowFromStmt(st));
  }
  sqlite3_finalize(st);
  return out;
}

QString firstName(sqlite3* db, const QString& sha) {
  sqlite3_stmt* st = nullptr;
  QString name;
  if (sqlite3_prepare_v2(db,
                         "SELECT name FROM mail_attachments WHERE blob_sha=?1 "
                         "ORDER BY id LIMIT 1;",
                         -1, &st, nullptr) != SQLITE_OK) {
    return name;
  }
  dbBindText(st, 1, sha);
  if (sqlite3_step(st) == SQLITE_ROW) {
    name = dbColText(st, 0);
  }
  sqlite3_finalize(st);
  return name;
}

}  // namespace

QVector<AttachmentGroup> MailDatabase::duplicateAttachmentGroups() const {
  QVector<AttachmentGroup> out;
  if (!m_db) {
    return out;
  }
  sqlite3_stmt* st = nullptr;
  const char* q =
      "SELECT a.blob_sha, COALESCE(b.size_bytes,0) FROM mail_attachments a "
      "LEFT JOIN blobs b ON b.sha256=a.blob_sha "
      "GROUP BY a.blob_sha HAVING COUNT(DISTINCT a.mail_id) >= 2 "
      "ORDER BY COUNT(DISTINCT a.mail_id) DESC LIMIT 50;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  while (sqlite3_step(st) == SQLITE_ROW) {
    AttachmentGroup g;
    g.sha256 = dbColText(st, 0);
    g.sizeBytes = sqlite3_column_int64(st, 1);
    g.name = firstName(m_db, g.sha256);
    g.mails = mailsForBlob(m_db, g.sha256);
    out.append(g);
  }
  sqlite3_finalize(st);
  return out;
}

QVector<AttachmentGroup> MailDatabase::largeAttachmentGroups(
    qint64 minBytes, qint64 olderThanMs) const {
  QVector<AttachmentGroup> out;
  if (!m_db) {
    return out;
  }
  const char* q =
      "SELECT b.sha256, b.rel_path, b.size_bytes FROM blobs b "
      "WHERE b.compressed=0 AND b.size_bytes >= ?1 AND EXISTS ("
      "SELECT 1 FROM mail_attachments a JOIN mails m ON m.id=a.mail_id "
      "WHERE a.blob_sha=b.sha256 AND m.sent_at < ?2 AND m.pinned=0 "
      "AND m.backed_up=1) "
      "ORDER BY b.size_bytes DESC LIMIT 50;";
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  sqlite3_bind_int64(st, 1, minBytes);
  sqlite3_bind_int64(st, 2, olderThanMs);
  while (sqlite3_step(st) == SQLITE_ROW) {
    AttachmentGroup g;
    g.sha256 = dbColText(st, 0);
    g.relPath = dbColText(st, 1);
    g.sizeBytes = sqlite3_column_int64(st, 2);
    g.name = firstName(m_db, g.sha256);
    g.mails = mailsForBlob(m_db, g.sha256);
    out.append(g);
  }
  sqlite3_finalize(st);
  return out;
}

QVector<AttachmentGroup> MailDatabase::allBlobGroups() const {
  QVector<AttachmentGroup> out;
  if (!m_db) {
    return out;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db,
                         "SELECT sha256, rel_path, size_bytes FROM blobs;", -1,
                         &st, nullptr) != SQLITE_OK) {
    return out;
  }
  while (sqlite3_step(st) == SQLITE_ROW) {
    AttachmentGroup g;
    g.sha256 = dbColText(st, 0);
    g.relPath = dbColText(st, 1);
    g.sizeBytes = sqlite3_column_int64(st, 2);
    g.mails = mailsForBlob(m_db, g.sha256);
    out.append(g);
  }
  sqlite3_finalize(st);
  return out;
}
