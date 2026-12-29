#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

namespace {
int scalarInt(sqlite3* db, const char* sql) {
  sqlite3_stmt* st = nullptr;
  int out = 0;
  if (sqlite3_prepare_v2(db, sql, -1, &st, nullptr) != SQLITE_OK) {
    return 0;
  }
  if (sqlite3_step(st) == SQLITE_ROW) {
    out = sqlite3_column_int(st, 0);
  }
  sqlite3_finalize(st);
  return out;
}
}  // namespace

int MailDatabase::countMails() const {
  return m_db ? scalarInt(m_db, "SELECT COUNT(*) FROM mails;") : 0;
}

int MailDatabase::countBlobs() const {
  return m_db ? scalarInt(m_db, "SELECT COUNT(*) FROM blobs;") : 0;
}

int MailDatabase::countAttachmentLinks() const {
  return m_db ? scalarInt(m_db, "SELECT COUNT(*) FROM mail_attachments;") : 0;
}

QHash<QString, int> MailDatabase::folderCounts() const {
  QHash<QString, int> out;
  if (!m_db) {
    return out;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, "SELECT folder, COUNT(*) FROM mails "
                               "GROUP BY folder;",
                         -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  while (sqlite3_step(st) == SQLITE_ROW) {
    out.insert(dbColText(st, 0), sqlite3_column_int(st, 1));
  }
  sqlite3_finalize(st);
  return out;
}

QHash<int, int> MailDatabase::priorityCounts() const {
  QHash<int, int> out;
  if (!m_db) {
    return out;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, "SELECT priority, COUNT(*) FROM mails "
                               "GROUP BY priority;",
                         -1, &st, nullptr) != SQLITE_OK) {
    return out;
  }
  while (sqlite3_step(st) == SQLITE_ROW) {
    out.insert(sqlite3_column_int(st, 0), sqlite3_column_int(st, 1));
  }
  sqlite3_finalize(st);
  return out;
}

QVector<MailRow> MailDatabase::rowsOlderThan(qint64 cutoffMs) const {
  QVector<MailRow> out;
  if (!m_db) {
    return out;
  }
  const QString sql = QStringLiteral("SELECT %1 FROM mails m "
                                     "WHERE m.sent_at < ?1 AND m.pinned=0 "
                                     "AND m.backed_up=1 "
                                     "ORDER BY m.sent_at ASC;")
                          .arg(QString::fromLatin1(kMailSelectCols));
  sqlite3_stmt* st = nullptr;
  const QByteArray q = sql.toUtf8();
  if (sqlite3_prepare_v2(m_db, q.constData(), -1, &st, nullptr) !=
      SQLITE_OK) {
    return out;
  }
  sqlite3_bind_int64(st, 1, cutoffMs);
  while (sqlite3_step(st) == SQLITE_ROW) {
    out.append(mailRowFromStmt(st));
  }
  sqlite3_finalize(st);
  return out;
}
