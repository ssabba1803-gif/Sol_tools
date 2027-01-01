#include "core/MailDatabase.h"

#include <sqlite3.h>

#include <QFile>

#include "core/ErrorUtil.h"
#include "core/MailDbUtil.h"

namespace {

const char* kSchemaSql =
    "CREATE TABLE IF NOT EXISTS meta("
    " key TEXT PRIMARY KEY, value TEXT NOT NULL);"
    "CREATE TABLE IF NOT EXISTS mails("
    " id INTEGER PRIMARY KEY AUTOINCREMENT,"
    " source_key TEXT NOT NULL UNIQUE,"
    " message_id TEXT NOT NULL DEFAULT '',"
    " subject TEXT NOT NULL DEFAULT '',"
    " from_name TEXT NOT NULL DEFAULT '',"
    " from_addr TEXT NOT NULL DEFAULT '',"
    " to_addrs TEXT NOT NULL DEFAULT '',"
    " cc_addrs TEXT NOT NULL DEFAULT '',"
    " sent_at INTEGER NOT NULL DEFAULT 0,"
    " body_html TEXT NOT NULL DEFAULT '',"
    " body_text TEXT NOT NULL DEFAULT '',"
    " size_bytes INTEGER NOT NULL DEFAULT 0,"
    " has_attach INTEGER NOT NULL DEFAULT 0,"
    " folder TEXT NOT NULL DEFAULT 'INBOX',"
    " entry_id TEXT NOT NULL DEFAULT '',"
    " priority INTEGER NOT NULL DEFAULT -1,"
    " ai_summary TEXT NOT NULL DEFAULT '',"
    " project_tag TEXT NOT NULL DEFAULT '',"
    " ai_state INTEGER NOT NULL DEFAULT 0,"
    " pinned INTEGER NOT NULL DEFAULT 0,"
    " backed_up INTEGER NOT NULL DEFAULT 0,"
    " read_at INTEGER NOT NULL DEFAULT 0,"
    " flagged INTEGER NOT NULL DEFAULT 0,"
    " imported_at INTEGER NOT NULL DEFAULT 0);"
    "CREATE TABLE IF NOT EXISTS blobs("
    " sha256 TEXT PRIMARY KEY,"
    " rel_path TEXT NOT NULL,"
    " size_bytes INTEGER NOT NULL DEFAULT 0,"
    " orig_size INTEGER NOT NULL DEFAULT 0,"
    " compressed INTEGER NOT NULL DEFAULT 0,"
    " created_at INTEGER NOT NULL DEFAULT 0);"
    "CREATE TABLE IF NOT EXISTS mail_attachments("
    " id INTEGER PRIMARY KEY AUTOINCREMENT,"
    " mail_id INTEGER NOT NULL,"
    " blob_sha TEXT NOT NULL,"
    " name TEXT NOT NULL DEFAULT '',"
    " mime TEXT NOT NULL DEFAULT '',"
    " size_bytes INTEGER NOT NULL DEFAULT 0,"
    " content_id TEXT NOT NULL DEFAULT '',"
    " inline_disp INTEGER NOT NULL DEFAULT 0);"
    "CREATE TABLE IF NOT EXISTS cleanup_candidates("
    " id INTEGER PRIMARY KEY AUTOINCREMENT,"
    " kind TEXT NOT NULL, title TEXT NOT NULL, detail TEXT NOT NULL,"
    " mail_ids TEXT NOT NULL DEFAULT '', blob_sha TEXT NOT NULL DEFAULT '',"
    " bytes INTEGER NOT NULL DEFAULT 0,"
    " action TEXT NOT NULL DEFAULT 'delete',"
    " status TEXT NOT NULL DEFAULT 'pending',"
    " created_at INTEGER NOT NULL DEFAULT 0);"
    "CREATE INDEX IF NOT EXISTS idx_mails_sent ON mails(sent_at DESC);"
    "CREATE INDEX IF NOT EXISTS idx_mails_backed ON mails(backed_up);"
    "CREATE INDEX IF NOT EXISTS idx_mails_folder ON mails(folder);"
    "CREATE INDEX IF NOT EXISTS idx_att_mail ON mail_attachments(mail_id);"
    "CREATE INDEX IF NOT EXISTS idx_att_sha ON mail_attachments(blob_sha);"
    "CREATE VIRTUAL TABLE IF NOT EXISTS mails_fts USING fts5("
    " subject, body_text, from_name, from_addr, to_addrs, attachment_names,"
    " tokenize='unicode61 remove_diacritics 2');";
}  // namespace

MailDatabase::MailDatabase() = default;
MailDatabase::~MailDatabase() {
  close();
}

void MailDatabase::setErr(const QString& msg) const {
  m_err = msg;
}

bool MailDatabase::open(const QString& path, QString* err) {
  close();
  const QByteArray p = path.toUtf8();
  const int rc = sqlite3_open_v2(p.constData(), &m_db,
                                 SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE |
                                     SQLITE_OPEN_FULLMUTEX,
                                 nullptr);
  if (rc != SQLITE_OK) {
    setErr(sqlite3_errmsg(m_db));
    setErrText(err, m_err);
    close();
    return false;
  }
  sqlite3_busy_timeout(m_db, 3000);
  if (!runSchema()) {
    setErrText(err, m_err);
    close();
    return false;
  }
  return true;
}

void MailDatabase::close() {
  if (m_db) {
    sqlite3_close(m_db);
    m_db = nullptr;
  }
}

bool MailDatabase::exec(const QString& sql) {
  if (!m_db) {
    return false;
  }
  char* errMsg = nullptr;
  const QByteArray s = sql.toUtf8();
  if (sqlite3_exec(m_db, s.constData(), nullptr, nullptr, &errMsg) !=
      SQLITE_OK) {
    m_err = errMsg ? QString::fromUtf8(errMsg) : QStringLiteral("SQL 오류");
    sqlite3_free(errMsg);
    return false;
  }
  return true;
}

bool MailDatabase::runSchema() {
  if (!exec(QStringLiteral("PRAGMA journal_mode=WAL;"))) {
    return false;
  }
  exec(QStringLiteral("PRAGMA synchronous=NORMAL; PRAGMA temp_store=MEMORY;"));
  // Zero freed pages so deleted mail bodies do not linger in the DB file.
  exec(QStringLiteral("PRAGMA secure_delete=ON;"));
  if (!exec(QString::fromLatin1(kSchemaSql))) {
    return false;
  }
  return migrateReadState() && migrateFlagged();
}

bool MailDatabase::begin() {
  return exec(QStringLiteral("BEGIN IMMEDIATE;"));
}

bool MailDatabase::commit() {
  return exec(QStringLiteral("COMMIT;"));
}

bool MailDatabase::rollback() {
  return exec(QStringLiteral("ROLLBACK;"));
}
