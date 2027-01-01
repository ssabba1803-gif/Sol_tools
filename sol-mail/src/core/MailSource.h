#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

#include "core/MailTypes.h"

using ProgressCallback = std::function<void(const QString&)>;

// Which mail folders are synced (INBOX + Sent + Deleted Items by default,
// plus user folders).
struct FolderPolicy {
  bool inbox = true;
  bool sent = true;
  bool deleted = true;
  QStringList extra;
};

// IMAP origin of one fetched mail: the caller can put the UID back on the
// persisted per-folder retry list when the local import/commit fails.
struct ImapUidOrigin {
  QString metaKey;  // DB meta key of the folder-scoped retry list
  qint64 uidValidity = 0;
  quint32 uid = 0;
};

struct FetchResult {
  QVector<RawMail> mails;
  QVector<ImapUidOrigin> uidOrigins;  // IMAP only, parallel to mails
  QString error;  // fatal, or accumulated per-folder/per-mail problems
  int failed = 0;  // mails whose FETCH failed (left unseen for a retry)
  bool ok() const { return error.isEmpty(); }
};

class IMailSource {
 public:
  using SeenFn = std::function<bool(const QString& sourceKey)>;
  virtual ~IMailSource() = default;
  virtual QString kind() const = 0;
  virtual QString displayName() const = 0;
  virtual bool testConnection(QString* err) = 0;
  virtual FetchResult fetchSince(qint64 sinceMs,
                                 const FolderPolicy& policy) = 0;
  // Already-imported sourceKey filter: sources that can cheaply enumerate
  // their items (.eml folder) skip known ones without relying on mtime.
  virtual void setSeenFilter(SeenFn fn) { Q_UNUSED(fn); }
  virtual void setProgress(ProgressCallback cb) { Q_UNUSED(cb); }
  // Per-folder retry list for UIDs whose FETCH failed (IMAP). Callers may
  // persist it so a failed UID survives the recent window sliding past it.
  using FailedUidLoadFn =
      std::function<QStringList(const QString& mailbox, qint64 uidValidity)>;
  using FailedUidSaveFn =
      std::function<void(const QString& mailbox, qint64 uidValidity,
                         const QStringList& uids)>;
  virtual void setFailedUidStore(FailedUidLoadFn load, FailedUidSaveFn save) {
    Q_UNUSED(load);
    Q_UNUSED(save);
  }
  virtual bool openInOutlook(const MailRow& row, QString* err);
  virtual void cancel() {}
};

FolderPolicy folderPolicyFromSettings(const struct AppSettings& s);
QString canonicalFolderName(const QString& rawFolder);
bool folderIncluded(const FolderPolicy& policy, const QString& folder);
QStringList parseFolderList(const QString& commaSeparated);
