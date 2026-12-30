#pragma once

#include <QString>

// Classic Outlook COM fetch policy shared by Windows code and unit tests.
// - First sync (sinceMs == 0): read at most the latest 500 mails per folder.
// - Incremental sync (sinceMs > 0): scan newest-first and stop when older.
inline constexpr int kOutlookFirstSyncMax = 500;

int outlookFolderLimit(qint64 sinceMs, int totalItems);
QString outlookFolderLabel(const QString& folder);
QString outlookProgressText(const QString& folder, int read, int total);
