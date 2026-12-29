#pragma once

#include "core/MailSource.h"

class EmlFolderSource : public IMailSource {
 public:
  explicit EmlFolderSource(const QString& folder);
  QString kind() const override { return QStringLiteral("eml"); }
  QString displayName() const override;
  bool testConnection(QString* err) override;
  FetchResult fetchSince(qint64 sinceMs, const FolderPolicy& policy) override;
  int scanCount() const { return m_scanCount; }

 private:
  QString m_folder;
  int m_scanCount = 0;
};
