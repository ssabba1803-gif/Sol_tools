#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

namespace {

// GLOB pattern for the current key shape: pst:<16 lowercase hex>:...
QString newPstKeyGlob() {
  QString p = QStringLiteral("pst:");
  for (int i = 0; i < 16; ++i) {
    p += QStringLiteral("[0-9a-f]");
  }
  p += QStringLiteral(":*");
  return p;
}

}  // namespace

int MailDatabase::countSourceKeyPrefix(const QString& prefix) const {
  if (!m_db || prefix.isEmpty()) {
    return 0;
  }
  sqlite3_stmt* st = nullptr;
  const char* q =
      "SELECT COUNT(*) FROM mails "
      "WHERE substr(source_key,1,length(?1))=?1;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return 0;
  }
  dbBindText(st, 1, prefix);
  int n = 0;
  if (sqlite3_step(st) == SQLITE_ROW) {
    n = sqlite3_column_int(st, 0);
  }
  sqlite3_finalize(st);
  return n;
}

bool MailDatabase::pstOtherSourceUnder(const QString& stem,
                                       const QString& sourceId) const {
  if (!m_db) {
    return false;
  }
  const char* q =
      "SELECT 1 FROM mails WHERE "
      "(folder=?1 OR substr(folder,1,length(?2))=?2) "
      "AND source_key GLOB ?4 AND substr(source_key,1,length(?3))<>?3 "
      "LIMIT 1;";
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  const QString root = QStringLiteral("PST/") + stem;
  dbBindText(st, 1, root);
  dbBindText(st, 2, root + QLatin1Char('/'));
  dbBindText(st, 3, QStringLiteral("pst:") + sourceId + QLatin1Char(':'));
  dbBindText(st, 4, newPstKeyGlob());
  const bool found = sqlite3_step(st) == SQLITE_ROW;
  sqlite3_finalize(st);
  return found;
}

bool MailDatabase::renameSourceKey(const QString& oldKey,
                                   const QString& newKey) {
  if (!m_db || oldKey == newKey || hasSourceKey(newKey)) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "UPDATE mails SET source_key=?1 WHERE source_key=?2;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return false;
  }
  dbBindText(st, 1, newKey);
  dbBindText(st, 2, oldKey);
  const bool ok =
      sqlite3_step(st) == SQLITE_DONE && sqlite3_changes(m_db) > 0;
  sqlite3_finalize(st);
  return ok;
}
