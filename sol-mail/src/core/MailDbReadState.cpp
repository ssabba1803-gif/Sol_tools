#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

namespace {

// v1.3: read/unread tracking ("받은편지함 읽은 메일 어둡게"). Older databases
// are upgraded in place; new ones already get the column from the schema.
bool hasReadAtColumn(sqlite3* db) {
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(db, "PRAGMA table_info(mails);", -1, &st, nullptr) !=
      SQLITE_OK) {
    return false;
  }
  bool found = false;
  while (sqlite3_step(st) == SQLITE_ROW) {
    const QByteArray name = QByteArray(
        reinterpret_cast<const char*>(sqlite3_column_text(st, 1)));
    if (name == "read_at") {
      found = true;
      break;
    }
  }
  sqlite3_finalize(st);
  return found;
}

}  // namespace

bool MailDatabase::migrateReadState() {
  if (!m_db) {
    return false;
  }
  if (hasReadAtColumn(m_db)) {
    return true;
  }
  const bool ok = exec(QStringLiteral(
      "ALTER TABLE mails ADD COLUMN read_at INTEGER NOT NULL DEFAULT 0;"));
  exec(QStringLiteral(
      "CREATE INDEX IF NOT EXISTS idx_mails_read ON mails(read_at);"));
  return ok;
}

bool MailDatabase::markRead(qint64 id, qint64 nowMs) {
  if (!m_db || id <= 0) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "UPDATE mails SET read_at=?1 WHERE id=?2 AND read_at=0;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    return false;
  }
  sqlite3_bind_int64(st, 1, nowMs > 0 ? nowMs : 1);
  sqlite3_bind_int64(st, 2, id);
  const int rc = sqlite3_step(st);
  sqlite3_finalize(st);
  return rc == SQLITE_DONE && sqlite3_changes(m_db) > 0;
}
