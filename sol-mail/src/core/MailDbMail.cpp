#include "core/MailDatabase.h"

#include <sqlite3.h>

#include "core/MailDbUtil.h"

bool MailDatabase::hasSourceKey(const QString& key) const {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, "SELECT 1 FROM mails WHERE source_key=?1;", -1,
                         &st, nullptr) != SQLITE_OK) {
    return false;
  }
  dbBindText(st, 1, key);
  const bool found = sqlite3_step(st) == SQLITE_ROW;
  sqlite3_finalize(st);
  return found;
}

qint64 MailDatabase::insertMail(const RawMail& m, int attachCount,
                                qint64 importedAt) {
  if (!m_db) {
    return -1;
  }
  const char* q =
      "INSERT INTO mails(source_key, message_id, subject, from_name, "
      "from_addr, to_addrs, cc_addrs, sent_at, body_html, body_text, "
      "size_bytes, has_attach, folder, entry_id, imported_at) "
      "VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13,?14,?15);";
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    return -1;
  }
  dbBindText(st, 1, m.sourceKey);
  dbBindText(st, 2, m.messageId);
  dbBindText(st, 3, m.subject);
  dbBindText(st, 4, m.fromName);
  dbBindText(st, 5, m.fromAddr);
  dbBindText(st, 6, m.to.join(QStringLiteral(", ")));
  dbBindText(st, 7, m.cc.join(QStringLiteral(", ")));
  sqlite3_bind_int64(st, 8, m.sentAt);
  dbBindText(st, 9, m.bodyHtml);
  dbBindText(st, 10, m.bodyText);
  sqlite3_bind_int64(st, 11, m.sizeBytes);
  sqlite3_bind_int(st, 12, attachCount > 0 ? 1 : 0);
  dbBindText(st, 13, m.folder);
  dbBindText(st, 14, m.entryId);
  sqlite3_bind_int64(st, 15, importedAt);
  const int rc = sqlite3_step(st);
  sqlite3_finalize(st);
  if (rc != SQLITE_DONE) {
    setErr(sqlite3_errmsg(m_db));
    return -1;
  }
  return sqlite3_last_insert_rowid(m_db);
}

void MailDatabase::setFts(qint64 id, const RawMail& m,
                          const QStringList& attachNames) {
  if (!m_db) {
    return;
  }
  sqlite3_stmt* del = nullptr;
  if (sqlite3_prepare_v2(m_db, "DELETE FROM mails_fts WHERE rowid=?1;", -1,
                         &del, nullptr) == SQLITE_OK) {
    sqlite3_bind_int64(del, 1, id);
    sqlite3_step(del);
    sqlite3_finalize(del);
  }
  const char* q =
      "INSERT INTO mails_fts(rowid, subject, body_text, from_name, from_addr, "
      "to_addrs, attachment_names) VALUES(?1,?2,?3,?4,?5,?6,?7);";
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(m_db, q, -1, &st, nullptr) != SQLITE_OK) {
    return;
  }
  sqlite3_bind_int64(st, 1, id);
  dbBindText(st, 2, m.subject);
  dbBindText(st, 3, m.bodyText);
  dbBindText(st, 4, m.fromName);
  dbBindText(st, 5, m.fromAddr);
  dbBindText(st, 6, m.to.join(QStringLiteral(", ")));
  dbBindText(st, 7, attachNames.join(QStringLiteral(" ")));
  sqlite3_step(st);
  sqlite3_finalize(st);
}

MailDetail MailDatabase::getMail(qint64 id) const {
  MailDetail d;
  if (!m_db) {
    return d;
  }
  const QString sql = QStringLiteral("SELECT %1, m.body_html, m.body_text "
                                     "FROM mails m WHERE m.id=?1;")
                          .arg(QString::fromLatin1(kMailSelectCols));
  sqlite3_stmt* st = nullptr;
  const QByteArray q = sql.toUtf8();
  if (sqlite3_prepare_v2(m_db, q.constData(), -1, &st, nullptr) !=
      SQLITE_OK) {
    return d;
  }
  sqlite3_bind_int64(st, 1, id);
  if (sqlite3_step(st) == SQLITE_ROW) {
    d.row = mailRowFromStmt(st);
    d.bodyHtml = dbColText(st, 18);
    d.bodyText = dbColText(st, 19);
    d.attachments = attachmentsFor(id);
  }
  sqlite3_finalize(st);
  return d;
}

bool MailDatabase::deleteMail(qint64 id) {
  if (!m_db) {
    return false;
  }
  sqlite3_stmt* a = nullptr;
  if (sqlite3_prepare_v2(m_db, "DELETE FROM mail_attachments WHERE mail_id=?1;",
                         -1, &a, nullptr) == SQLITE_OK) {
    sqlite3_bind_int64(a, 1, id);
    sqlite3_step(a);
    sqlite3_finalize(a);
  }
  sqlite3_stmt* f = nullptr;
  if (sqlite3_prepare_v2(m_db, "DELETE FROM mails_fts WHERE rowid=?1;", -1,
                         &f, nullptr) == SQLITE_OK) {
    sqlite3_bind_int64(f, 1, id);
    sqlite3_step(f);
    sqlite3_finalize(f);
  }
  sqlite3_stmt* m = nullptr;
  if (sqlite3_prepare_v2(m_db, "DELETE FROM mails WHERE id=?1;", -1, &m,
                         nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_int64(m, 1, id);
  const bool ok = sqlite3_step(m) == SQLITE_DONE;
  sqlite3_finalize(m);
  return ok;
}
