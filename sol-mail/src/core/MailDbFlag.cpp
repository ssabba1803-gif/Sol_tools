#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

namespace {

// v1.5: one-click follow-up flag ("고정"). Reads table_info so databases
// created before v1.5 are upgraded in place without losing rows.
bool hasColumn(sqlite3* db, const char* column) {
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(db, "PRAGMA table_info(mails);", -1, &st,
                         nullptr) != SQLITE_OK) {
    return false;
  }
  bool found = false;
  while (sqlite3_step(st) == SQLITE_ROW) {
    const unsigned char* p = sqlite3_column_text(st, 1);
    if (p && QByteArray(reinterpret_cast<const char*>(p)) == column) {
      found = true;
      break;
    }
  }
  sqlite3_finalize(st);
  return found;
}

int scalarCount(sqlite3* db, const char* sql) {
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(db, sql, -1, &st, nullptr) != SQLITE_OK) {
    return 0;
  }
  int n = 0;
  if (sqlite3_step(st) == SQLITE_ROW) {
    n = sqlite3_column_int(st, 0);
  }
  sqlite3_finalize(st);
  return n;
}

}  // namespace

bool MailDatabase::migrateFlagged() {
  if (!m_db) {
    return false;
  }
  const bool present = hasColumn(m_db, "flagged");
  const bool altered = present ||
      exec(QStringLiteral(
          "ALTER TABLE mails ADD COLUMN flagged INTEGER NOT NULL DEFAULT 0;"));
  if (!altered) {
    return false;
  }
  exec(QStringLiteral(
      "CREATE INDEX IF NOT EXISTS idx_mails_flagged ON mails(flagged);"));
  return true;
}

bool MailDatabase::setFlagged(qint64 id, bool flagged) {
  if (!m_db || id <= 0) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "UPDATE mails SET flagged=?1 WHERE id=?2;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    return false;
  }
  sqlite3_bind_int(st, 1, flagged ? 1 : 0);
  sqlite3_bind_int64(st, 2, id);
  const int rc = sqlite3_step(st);
  sqlite3_finalize(st);
  return rc == SQLITE_DONE;
}

int MailDatabase::setFlaggedState(const QVector<qint64>& ids, bool flagged) {
  if (!m_db || ids.isEmpty()) {
    return 0;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = flagged
      ? "UPDATE mails SET flagged=1 WHERE id=?1 AND flagged=0;"
      : "UPDATE mails SET flagged=0 WHERE id=?1 AND flagged<>0;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    return 0;
  }
  int n = 0;
  for (qint64 id : ids) {
    if (id <= 0) {
      continue;
    }
    sqlite3_bind_int64(st, 1, id);
    if (sqlite3_step(st) == SQLITE_DONE) {
      n += sqlite3_changes(m_db);
    }
    sqlite3_reset(st);
  }
  sqlite3_finalize(st);
  return n;
}

int MailDatabase::countFlagged() const {
  if (!m_db) {
    return 0;
  }
  return scalarCount(m_db, "SELECT COUNT(*) FROM mails WHERE flagged=1;");
}

int MailDatabase::countUnread() const {
  if (!m_db) {
    return 0;
  }
  return scalarCount(m_db, "SELECT COUNT(*) FROM mails WHERE read_at=0;");
}
