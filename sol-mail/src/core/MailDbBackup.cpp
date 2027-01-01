#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

namespace {

QVector<MailRow> stepRows(sqlite3_stmt* st) {
  QVector<MailRow> out;
  while (sqlite3_step(st) == SQLITE_ROW) {
    out.append(mailRowFromStmt(st));
  }
  return out;
}

}  // namespace

QVector<MailRow> MailDatabase::pendingBackupMails(int limit) const {
  if (!m_db) {
    return {};
  }
  const QString sql = QStringLiteral("SELECT %1 FROM mails m "
                                     "WHERE m.backed_up=0 ORDER BY m.sent_at "
                                     "ASC, m.id ASC LIMIT ?1;")
                          .arg(QString::fromLatin1(kMailSelectCols));
  sqlite3_stmt* st = nullptr;
  const QByteArray q = sql.toUtf8();
  if (sqlite3_prepare_v2(m_db, q.constData(), -1, &st, nullptr) !=
      SQLITE_OK) {
    return {};
  }
  sqlite3_bind_int(st, 1, limit);
  QVector<MailRow> out = stepRows(st);
  sqlite3_finalize(st);
  return out;
}

// Keyset page after (afterSentAt, afterId): failed mails stay pending for
// the next run yet never block later pages of the current run.
QVector<MailRow> MailDatabase::pendingBackupMailsAfter(
    qint64 afterSentAt, qint64 afterId, int limit) const {
  if (!m_db) {
    return {};
  }
  const QString sql =
      QStringLiteral("SELECT %1 FROM mails m WHERE m.backed_up=0 AND "
                     "(m.sent_at > ?1 OR (m.sent_at = ?1 AND m.id > ?2)) "
                     "ORDER BY m.sent_at ASC, m.id ASC LIMIT ?3;")
          .arg(QString::fromLatin1(kMailSelectCols));
  sqlite3_stmt* st = nullptr;
  const QByteArray q = sql.toUtf8();
  if (sqlite3_prepare_v2(m_db, q.constData(), -1, &st, nullptr) !=
      SQLITE_OK) {
    return {};
  }
  sqlite3_bind_int64(st, 1, afterSentAt);
  sqlite3_bind_int64(st, 2, afterId);
  sqlite3_bind_int(st, 3, limit);
  QVector<MailRow> out = stepRows(st);
  sqlite3_finalize(st);
  return out;
}

int MailDatabase::countPendingBackupMails() const {
  if (!m_db) {
    return 0;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "SELECT COUNT(*) FROM mails WHERE backed_up=0;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return 0;
  }
  int n = 0;
  if (sqlite3_step(st) == SQLITE_ROW) {
    n = sqlite3_column_int(st, 0);
  }
  sqlite3_finalize(st);
  return n;
}
