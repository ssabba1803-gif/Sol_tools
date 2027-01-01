#pragma once

#include <sqlite3.h>

#include <QString>

#include "core/MailTypes.h"

inline const char* kMailSelectCols =
    "m.id, m.message_id, m.subject, m.from_name, m.from_addr, m.to_addrs, "
    "m.cc_addrs, m.sent_at, m.size_bytes, m.has_attach, m.priority, "
    "m.ai_summary, m.project_tag, m.ai_state, m.pinned, m.folder, "
    "m.source_key, m.entry_id, m.read_at, m.flagged";

inline QString dbColText(sqlite3_stmt* st, int c) {
  const unsigned char* p = sqlite3_column_text(st, c);
  if (!p) {
    return QString();
  }
  return QString::fromUtf8(reinterpret_cast<const char*>(p),
                           sqlite3_column_bytes(st, c));
}

inline void dbBindText(sqlite3_stmt* st, int idx, const QString& v) {
  const QByteArray b = v.toUtf8();
  sqlite3_bind_text(st, idx, b.constData(), b.size(), SQLITE_TRANSIENT);
}

inline MailRow mailRowFromStmt(sqlite3_stmt* st) {
  MailRow r;
  r.id = sqlite3_column_int64(st, 0);
  r.messageId = dbColText(st, 1);
  r.subject = dbColText(st, 2);
  r.fromName = dbColText(st, 3);
  r.fromAddr = dbColText(st, 4);
  r.toAddrs = dbColText(st, 5);
  r.ccAddrs = dbColText(st, 6);
  r.sentAt = sqlite3_column_int64(st, 7);
  r.sizeBytes = sqlite3_column_int64(st, 8);
  r.hasAttach = sqlite3_column_int(st, 9) != 0;
  r.priority = static_cast<Priority>(sqlite3_column_int(st, 10));
  r.aiSummary = dbColText(st, 11);
  r.projectTag = dbColText(st, 12);
  r.aiState = sqlite3_column_int(st, 13);
  r.pinned = sqlite3_column_int(st, 14) != 0;
  r.folder = dbColText(st, 15);
  r.sourceKey = dbColText(st, 16);
  r.entryId = dbColText(st, 17);
  r.isRead = sqlite3_column_int64(st, 18) != 0;
  r.flagged = sqlite3_column_int(st, 19) != 0;
  return r;
}
