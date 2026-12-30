#include "core/OutlookFetchPolicy.h"

#include <QtGlobal>

int outlookFolderLimit(qint64 sinceMs, int totalItems) {
  if (totalItems <= 0) {
    return 0;
  }
  if (sinceMs > 0) {
    return totalItems;
  }
  return qMin(totalItems, kOutlookFirstSyncMax);
}

QString outlookFolderLabel(const QString& folder) {
  if (folder == QStringLiteral("INBOX")) {
    return QStringLiteral("받은편지함");
  }
  if (folder == QStringLiteral("Sent")) {
    return QStringLiteral("보낸편지함");
  }
  return folder;
}

QString outlookProgressText(const QString& folder, int read, int total) {
  return QStringLiteral("%1 %2 / %3통 읽는 중…")
      .arg(outlookFolderLabel(folder))
      .arg(read)
      .arg(total);
}
