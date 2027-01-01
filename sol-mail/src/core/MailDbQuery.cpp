#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"
#include "core/SearchQuery.h"

namespace {

QString escapeLikeChars(const QString& in) {
  QString out = in;
  out.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
  out.replace(QLatin1Char('%'), QStringLiteral("\\%"));
  out.replace(QLatin1Char('_'), QStringLiteral("\\_"));
  return out;
}

QString escapeLike(const QString& in) {
  return QStringLiteral("%") + escapeLikeChars(in) + QStringLiteral("%");
}

void bindTexts(sqlite3_stmt* st, int* idx, const QString& value) {
  dbBindText(st, *idx, value);
  ++(*idx);
}

}  // namespace

QVector<MailRow> MailDatabase::listMails(const MailQuery& q) const {
  QVector<MailRow> out;
  if (!m_db) {
    return out;
  }
  QString sql = QStringLiteral("SELECT %1 FROM mails m WHERE 1=1")
                    .arg(QString::fromLatin1(kMailSelectCols));
  const QString fts = buildFtsMatch(q.text);
  if (!fts.isEmpty()) {
    sql += QStringLiteral(" AND m.id IN (SELECT rowid FROM mails_fts "
                          "WHERE mails_fts MATCH ?)");
  }
  if (!q.folder.trimmed().isEmpty()) {
    sql += QStringLiteral(" AND (m.folder = ? COLLATE NOCASE OR m.folder "
                          "LIKE ? ESCAPE '\\')");
  }
  if (!q.from.trimmed().isEmpty()) {
    sql += QStringLiteral(" AND (m.from_name LIKE ? ESCAPE '\\' OR "
                          "m.from_addr LIKE ? ESCAPE '\\')");
  }
  if (!q.to.trimmed().isEmpty()) {
    sql += QStringLiteral(" AND (m.to_addrs LIKE ? ESCAPE '\\' OR "
                          "m.cc_addrs LIKE ? ESCAPE '\\')");
  }
  if (q.hasAttach) {
    sql += QStringLiteral(" AND m.has_attach = 1");
  }
  if (q.flaggedOnly) {
    sql += QStringLiteral(" AND m.flagged = 1");
  }
  if (q.unreadOnly) {
    sql += QStringLiteral(" AND m.read_at = 0");
  }
  if (q.priority != -2) {
    sql += QStringLiteral(" AND m.priority = ?");
  }
  if (q.afterMs > 0) {
    sql += QStringLiteral(" AND m.sent_at >= ?");
  }
  if (q.beforeMs > 0) {
    sql += QStringLiteral(" AND m.sent_at < ?");
  }
  if (!q.onlyIds.isEmpty()) {
    QStringList marks;
    for (int i = 0; i < q.onlyIds.size(); ++i) {
      marks.append(QStringLiteral("?"));
    }
    sql += QStringLiteral(" AND m.id IN (%1)")
               .arg(marks.join(QStringLiteral(",")));
  }
  sql += QStringLiteral(
      " ORDER BY m.pinned DESC, m.sent_at DESC, m.id DESC LIMIT %1;")
             .arg(qBound(1, q.limit, 2000));
  sqlite3_stmt* st = nullptr;
  const QByteArray utf8 = sql.toUtf8();
  if (sqlite3_prepare_v2(m_db, utf8.constData(), -1, &st, nullptr) !=
      SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    return out;
  }
  int idx = 1;
  if (!fts.isEmpty()) {
    bindTexts(st, &idx, fts);
  }
  if (!q.folder.trimmed().isEmpty()) {
    const QString f = q.folder.trimmed();
    bindTexts(st, &idx, f);
    bindTexts(st, &idx,
              escapeLikeChars(f) + QStringLiteral("/%"));
  }
  if (!q.from.trimmed().isEmpty()) {
    const QString pat = escapeLike(q.from.trimmed());
    bindTexts(st, &idx, pat);
    bindTexts(st, &idx, pat);
  }
  if (!q.to.trimmed().isEmpty()) {
    const QString pat = escapeLike(q.to.trimmed());
    bindTexts(st, &idx, pat);
    bindTexts(st, &idx, pat);
  }
  if (q.priority != -2) {
    sqlite3_bind_int(st, idx++, q.priority);
  }
  if (q.afterMs > 0) {
    sqlite3_bind_int64(st, idx++, q.afterMs);
  }
  if (q.beforeMs > 0) {
    sqlite3_bind_int64(st, idx++, q.beforeMs);
  }
  for (qint64 id : q.onlyIds) {
    sqlite3_bind_int64(st, idx++, id);
  }
  while (sqlite3_step(st) == SQLITE_ROW) {
    out.append(mailRowFromStmt(st));
  }
  sqlite3_finalize(st);
  return out;
}
