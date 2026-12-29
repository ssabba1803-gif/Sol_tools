#pragma once

#include "core/MailSource.h"

// Windows Classic Outlook COM source. Uses the logged-in Outlook session;
// no password is ever stored by Sol Mail (monthly password changes are
// handled by Outlook itself).
class ClassicOutlookComSource : public IMailSource {
 public:
  ClassicOutlookComSource() = default;
  QString kind() const override { return QStringLiteral("com"); }
  QString displayName() const override;
  bool testConnection(QString* err) override;
  FetchResult fetchSince(qint64 sinceMs, const FolderPolicy& policy) override;
  bool openInOutlook(const MailRow& row, QString* err) override;
};
