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

struct FetchResult {
  QVector<RawMail> mails;
  QString error;
  bool ok() const { return error.isEmpty(); }
};

class IMailSource {
 public:
  virtual ~IMailSource() = default;
  virtual QString kind() const = 0;
  virtual QString displayName() const = 0;
  virtual bool testConnection(QString* err) = 0;
  virtual FetchResult fetchSince(qint64 sinceMs,
                                 const FolderPolicy& policy) = 0;
  virtual void setProgress(ProgressCallback cb) { Q_UNUSED(cb); }
  virtual bool openInOutlook(const MailRow& row, QString* err);
  virtual void cancel() {}
};

FolderPolicy folderPolicyFromSettings(const struct AppSettings& s);
QString canonicalFolderName(const QString& rawFolder);
bool folderIncluded(const FolderPolicy& policy, const QString& folder);
QStringList parseFolderList(const QString& commaSeparated);
