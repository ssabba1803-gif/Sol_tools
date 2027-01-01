#include "core/MailDatabase.h"

#include <sqlite3.h>

// Best-effort WAL cleanup after a delete: secure_delete zeroes freed pages,
// and TRUNCATE moves the frames back into the main DB and empties -wal so
// deleted bodies do not linger there until the next checkpoint. The result
// frame counters are checked (a PASSIVE checkpoint that stops early is not a
// completed cleanup), a TRUNCATE that cannot finish right now (for example
// SQLITE_BUSY while a reader still holds a snapshot) falls back to PASSIVE,
// and the TRUNCATE/PASSIVE frame status is recorded in lastError().
bool MailDatabase::compactAfterDelete() {
  if (!m_db) {
    return false;
  }
  int logFrames = -1;
  int doneFrames = -1;
  const int rc = sqlite3_wal_checkpoint_v2(
      m_db, nullptr, SQLITE_CHECKPOINT_TRUNCATE, &logFrames, &doneFrames);
  if (rc == SQLITE_OK && doneFrames == logFrames) {
    return true;
  }
  const QString detail = QString::fromUtf8(sqlite3_errmsg(m_db));
  int fbLog = -1;
  int fbDone = -1;
  const int fb = sqlite3_wal_checkpoint_v2(
      m_db, nullptr, SQLITE_CHECKPOINT_PASSIVE, &fbLog, &fbDone);
  const bool fbComplete = fb == SQLITE_OK && fbDone == fbLog;
  const QString fbText = fbComplete ? QStringLiteral("완료")
                                    : QStringLiteral("미완료");
  setErr(QStringLiteral("WAL TRUNCATE 체크포인트 미완료(%1: %2, "
                        "%3/%4 프레임) — PASSIVE 폴백 %5(%6/%7)")
             .arg(rc)
             .arg(detail)
             .arg(doneFrames)
             .arg(logFrames)
             .arg(fbText)
             .arg(fbDone)
             .arg(fbLog));
  return false;
}
