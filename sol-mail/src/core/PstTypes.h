#pragma once

#include <QSet>
#include <QString>
#include <QVector>

// Shared value types for the Classic Outlook .pst export (Sol Mail v1.2).
namespace pstbackup {

enum class ErrorCode {
  None,
  OutlookNotRunning,
  PolicyBlocked,
  DiskFull,
  BadPath,
  NoScope,
  IoError,
  Unknown
};

// Three-tier error: title -> cause -> action, shown to the user as-is.
struct Error {
  ErrorCode code = ErrorCode::None;
  QString title;
  QString cause;
  QString action;

  bool ok() const { return code == ErrorCode::None; }
  QString text() const;
};

Error makeError(ErrorCode code, const QString& title, const QString& cause,
                const QString& action);
Error makeNotRunningError();
Error makePolicyError(const QString& detail = QString());
Error makeDiskFullError(qint64 needBytes, qint64 availBytes);
Error makeBadPathError(const QString& path);
Error makeIoError(const QString& detail);
Error makeNoScopeError();

struct MailRef {
  QString entryId;
  QString sourceStoreId;  // COM store of the source folder (Windows)
  QString messageId;      // PR_INTERNET_MESSAGE_ID when present
  qint64 receivedMs = 0;
  QString subject;
  qint64 sizeBytes = 0;
};

struct ScanResult {
  QVector<MailRef> mails;
  qint64 totalBytes = 0;
  Error error;
};

struct Progress {
  QString label;  // folder label shown in the UI ("받은편지함" etc.)
  int done = 0;
  int total = 0;
  int copied = 0;
  int skipped = 0;
  int failed = 0;

  QString text() const;
};

// Stable de-duplication key: Message-ID + received time, or EntryID when
// Message-ID is absent (internal Exchange mail can lack it).
QString mailKey(const MailRef& m);

}  // namespace pstbackup
