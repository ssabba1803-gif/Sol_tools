#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

namespace {

QString joinIds(const QVector<qint64>& ids) {
  QStringList parts;
  for (qint64 id : ids) parts.append(QString::number(id));
  return parts.join(QLatin1Char(','));
}

QVector<qint64> splitIds(const QString& text) {
  QVector<qint64> out;
  for (const QString& p :
       text.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
    bool ok = false;
    const qint64 v = p.trimmed().toLongLong(&ok);
    if (ok) out.append(v);
  }
  return out;
}

CleanupCandidate readCandidate(sqlite3_stmt* st) {
  CleanupCandidate c;
  c.id = sqlite3_column_int64(st, 0);
  c.kind = dbColText(st, 1);
  c.title = dbColText(st, 2);
  c.detail = dbColText(st, 3);
  c.mailIds = splitIds(dbColText(st, 4));
  c.sha256 = dbColText(st, 5);
  c.bytes = sqlite3_column_int64(st, 6);
  c.action = dbColText(st, 7);
  c.status = dbColText(st, 8);
  c.createdAt = sqlite3_column_int64(st, 9);
  return c;
}
const char* kCandCols =
    "id, kind, title, detail, mail_ids, blob_sha, bytes, action, status, "
    "created_at";

}  // namespace

void MailDatabase::replacePendingCandidates(
    const QVector<CleanupCandidate>& cands, qint64 now) {
  if (!m_db) {
    return;
  }
  exec(QStringLiteral(
      "DELETE FROM cleanup_candidates WHERE status='pending';"));
  sqlite3_stmt* st = nullptr;
  const char* q =
      "INSERT INTO cleanup_candidates(kind, title, detail, mail_ids, "
      "blob_sha, bytes, action, status, created_at) "
      "VALUES(?1,?2,?3,?4,?5,?6,?7,'pending',?8);";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return;
  }
  for (const CleanupCandidate& c : cands) {
    dbBindText(st, 1, c.kind);
    dbBindText(st, 2, c.title);
    dbBindText(st, 3, c.detail);
    dbBindText(st, 4, joinIds(c.mailIds));
    dbBindText(st, 5, c.sha256);
    sqlite3_bind_int64(st, 6, c.bytes);
    dbBindText(st, 7,
               c.action.isEmpty() ? QStringLiteral("delete") : c.action);
    sqlite3_bind_int64(st, 8, now);
    sqlite3_step(st);
    sqlite3_reset(st);
  }
  sqlite3_finalize(st);
}

QVector<CleanupCandidate> MailDatabase::pendingCandidates() const {
  QVector<CleanupCandidate> out;
  if (!m_db) return out;
  const QString sql = QStringLiteral("SELECT %1 FROM cleanup_candidates "
                                     "WHERE status='pending' ORDER BY bytes "
                                     "DESC, id ASC;")
                          .arg(QString::fromLatin1(kCandCols));
  sqlite3_stmt* st = nullptr;
  const QByteArray q = sql.toUtf8();
  if (sqlite3_prepare_v2(m_db, q.constData(), -1, &st, nullptr) !=
      SQLITE_OK) {
    return out;
  }
  while (sqlite3_step(st) == SQLITE_ROW) {
    out.append(readCandidate(st));
  }
  sqlite3_finalize(st);
  return out;
}

int MailDatabase::pendingCandidateCount() const {
  if (!m_db) {
    return 0;
  }
  sqlite3_stmt* st = nullptr;
  int n = 0;
  const char* q = "SELECT COUNT(*) FROM cleanup_candidates "
                  "WHERE status='pending';";
  const int rc = sqlite3_prepare_v2(m_db, q, -1, &st, nullptr);
  if (rc == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW) {
    n = sqlite3_column_int(st, 0);
  }
  if (rc == SQLITE_OK) {
    sqlite3_finalize(st);
  }
  return n;
}

CleanupCandidate MailDatabase::candidate(qint64 id) const {
  CleanupCandidate c;
  if (!m_db) {
    return c;
  }
  const QString sql = QStringLiteral("SELECT %1 FROM cleanup_candidates "
                                     "WHERE id=?1;")
                          .arg(QString::fromLatin1(kCandCols));
  sqlite3_stmt* st = nullptr;
  const QByteArray q = sql.toUtf8();
  if (sqlite3_prepare_v2(m_db, q.constData(), -1, &st, nullptr) !=
      SQLITE_OK) {
    return c;
  }
  sqlite3_bind_int64(st, 1, id);
  if (sqlite3_step(st) == SQLITE_ROW) {
    c = readCandidate(st);
  }
  sqlite3_finalize(st);
  return c;
}
void MailDatabase::setCandidateStatus(qint64 id, const QString& status) {
  if (!m_db) {
    return;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "UPDATE cleanup_candidates SET status=?1 WHERE id=?2;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return;
  }
  dbBindText(st, 1, status);
  sqlite3_bind_int64(st, 2, id);
  sqlite3_step(st);
  sqlite3_finalize(st);
}
