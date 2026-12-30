#include "core/ClassicOutlookComSource.h"

#include "core/OutlookCom.h"

QString ClassicOutlookComSource::displayName() const {
  return QStringLiteral("Classic Outlook COM");
}

bool ClassicOutlookComSource::testConnection(QString* err) {
  return outlookcom::test(err);
}

FetchResult ClassicOutlookComSource::fetchSince(qint64 sinceMs,
                                                const FolderPolicy& policy) {
  FetchResult res;
  res.mails = outlookcom::fetch(sinceMs, policy, &res.error, m_progress);
  return res;
}

bool ClassicOutlookComSource::openInOutlook(const MailRow& row, QString* err) {
  const bool hasEntry = !row.entryId.trimmed().isEmpty();
  if (hasEntry && outlookcom::openEntry(row.entryId, err)) {
    return true;
  }
  if (err) {
    err->clear();
  }
  return IMailSource::openInOutlook(row, err);
}
