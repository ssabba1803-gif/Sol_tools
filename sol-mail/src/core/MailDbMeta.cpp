#include "core/MailDatabase.h"

#include <sqlite3.h>

#include <QFile>

#include "core/ErrorUtil.h"
#include "core/MailDbUtil.h"

QString MailDatabase::meta(const QString& key, const QString& def) const {
  if (!m_db) {
    return def;
  }
  sqlite3_stmt* st = nullptr;
  const QByteArray q = "SELECT value FROM meta WHERE key=?1;";
  if (sqlite3_prepare_v2(m_db, q.constData(), -1, &st, nullptr) != SQLITE_OK) {
    return def;
  }
  dbBindText(st, 1, key);
  QString out = def;
  if (sqlite3_step(st) == SQLITE_ROW) {
    out = dbColText(st, 0);
  }
  sqlite3_finalize(st);
  return out;
}

bool MailDatabase::setMeta(const QString& key, const QString& value) {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  const char* q = "INSERT INTO meta(key, value) VALUES(?1, ?2) "
                  "ON CONFLICT(key) DO UPDATE SET value=excluded.value;";
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    return false;
  }
  dbBindText(st, 1, key);
  dbBindText(st, 2, value);
  const int rc = sqlite3_step(st);
  sqlite3_finalize(st);
  return rc == SQLITE_DONE;
}

bool MailDatabase::vacuumInto(const QString& destPath, QString* err) {
  if (!m_db) {
    return false;
  }
  QFile::remove(destPath);
  QString esc = destPath;
  esc.replace(QLatin1Char('\''), QStringLiteral("''"));
  if (!exec(QStringLiteral("VACUUM INTO '%1';").arg(esc))) {
    setErrText(err, m_err);
    return false;
  }
  return true;
}
