#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

namespace {

// Runs one prepared UPDATE for every id and counts affected rows.
int runPerId(sqlite3* db, sqlite3_stmt* st, const QVector<qint64>& ids,
             const QString& textArg) {
  int n = 0;
  for (qint64 id : ids) {
    if (id <= 0) {
      continue;
    }
    if (!textArg.isNull()) {
      dbBindText(st, 1, textArg);
      sqlite3_bind_int64(st, 2, id);
    } else {
      sqlite3_bind_int64(st, 1, id);
    }
    if (sqlite3_step(st) == SQLITE_DONE) {
      n += sqlite3_changes(db);
    }
    sqlite3_reset(st);
  }
  return n;
}

}  // namespace

// v1.4: Delete key "지운편지함으로 이동" — local DB row only; the original
// Outlook server mail is never touched by Sol Mail.
int MailDatabase::moveToFolder(const QVector<qint64>& ids,
                               const QString& folder) {
  if (!m_db || ids.isEmpty()) {
    return 0;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "UPDATE mails SET folder=?1 WHERE id=?2 AND folder<>?1;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    return 0;
  }
  const int n = runPerId(m_db, st, ids, folder);
  sqlite3_finalize(st);
  return n;
}

// v1.4: Ctrl+Q (읽음) / Ctrl+U (안 읽음) bulk toggle on selected mails.
int MailDatabase::setReadState(const QVector<qint64>& ids, bool read,
                               qint64 nowMs) {
  if (!m_db || ids.isEmpty()) {
    return 0;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = read
      ? "UPDATE mails SET read_at=?1 WHERE id=?2 AND read_at=0;"
      : "UPDATE mails SET read_at=0 WHERE id=?1 AND read_at<>0;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    return 0;
  }
  int n = 0;
  const qint64 stamp = nowMs > 0 ? nowMs : 1;
  for (qint64 id : ids) {
    if (id <= 0) {
      continue;
    }
    if (read) {
      sqlite3_bind_int64(st, 1, stamp);
      sqlite3_bind_int64(st, 2, id);
    } else {
      sqlite3_bind_int64(st, 1, id);
    }
    if (sqlite3_step(st) == SQLITE_DONE) {
      n += sqlite3_changes(m_db);
    }
    sqlite3_reset(st);
  }
  sqlite3_finalize(st);
  return n;
}

// Best-effort WAL cleanup after a delete: secure_delete zeroes freed pages,
// and TRUNCATE moves the frames back into the main DB and empties -wal so
// deleted bodies do not linger there until the next checkpoint.
void MailDatabase::compactAfterDelete() {
  if (!m_db) {
    return;
  }
  sqlite3_wal_checkpoint_v2(m_db, nullptr, SQLITE_CHECKPOINT_TRUNCATE,
                            nullptr, nullptr);
}

// v1.4: Shift+Delete / 영구 삭제 — rows, FTS and attachment links go away
// from the local DB; blob files stay for the cleanup scan and the original
// Outlook server mail is untouched.
int MailDatabase::deleteMails(const QVector<qint64>& ids) {
  if (!m_db || ids.isEmpty()) {
    return 0;
  }
  int n = 0;
  for (qint64 id : ids) {
    if (id <= 0) {
      continue;
    }
    if (!deleteMail(id)) {
      continue;
    }
    if (sqlite3_changes(m_db) > 0) {
      ++n;
    }
  }
  if (n > 0) {
    compactAfterDelete();
  }
  return n;
}
