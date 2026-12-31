#include "core/MailSource.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QUrl>

#include "core/AppSettings.h"
#include "core/ErrorUtil.h"

bool IMailSource::openInOutlook(const MailRow& row, QString* err) {
  const QFileInfo fi(row.sourceKey);
  if (!fi.exists() || !fi.isFile()) {
    setErrText(err, QStringLiteral("원본 .eml 파일이 없어 열 수 없습니다."));
    return false;
  }
  const QUrl u = QUrl::fromLocalFile(fi.absoluteFilePath());
  if (!QDesktopServices::openUrl(u)) {
    setErrText(err, QStringLiteral("기본 메일 앱으로 열 수 없습니다."));
    return false;
  }
  return true;
}

QString canonicalFolderName(const QString& rawFolder) {
  QString raw = rawFolder.trimmed();
  raw.replace(QLatin1Char('\\'), QLatin1Char('/'));
  while (raw.startsWith(QLatin1Char('/'))) {
    raw.remove(0, 1);
  }
  while (raw.endsWith(QLatin1Char('/'))) {
    raw.chop(1);
  }
  if (raw.isEmpty() || raw == QStringLiteral(".")) {
    return QStringLiteral("INBOX");
  }
  const QString first = raw.section(QLatin1Char('/'), 0, 0).trimmed();
  const QString lower = first.toLower();
  if (lower == QStringLiteral("inbox") || first == QStringLiteral("받은편지함")) {
    return QStringLiteral("INBOX");
  }
  const bool isSent =
      lower.contains(QStringLiteral("sent")) ||
      first.contains(QStringLiteral("보낸편지함")) ||
      first.contains(QStringLiteral("보낸메일"));
  if (isSent) {
    return QStringLiteral("Sent");
  }
  const bool isDeleted =
      lower == QStringLiteral("deleted items") ||
      lower == QStringLiteral("deleted") ||
      lower == QStringLiteral("trash") ||
      first.contains(QStringLiteral("지운편지함")) ||
      first.contains(QStringLiteral("지운 편지함")) ||
      first.contains(QStringLiteral("삭제된 항목")) ||
      first.contains(QStringLiteral("삭제 항목"));
  if (isDeleted) {
    return QStringLiteral("Deleted");
  }
  return raw;
}

QStringList parseFolderList(const QString& commaSeparated) {
  QStringList out;
  const QStringList parts = commaSeparated.split(QLatin1Char(','));
  for (const QString& p : parts) {
    const QString t = p.trimmed();
    if (!t.isEmpty() && !out.contains(t, Qt::CaseInsensitive)) {
      out.append(t);
    }
  }
  return out;
}

bool folderIncluded(const FolderPolicy& policy, const QString& folder) {
  const QString c = canonicalFolderName(folder);
  if (c == QStringLiteral("INBOX")) {
    return policy.inbox;
  }
  if (c == QStringLiteral("Sent")) {
    return policy.sent;
  }
  if (c == QStringLiteral("Deleted")) {
    return policy.deleted;
  }
  for (const QString& e : policy.extra) {
    const QString want = canonicalFolderName(e);
    if (want == QStringLiteral("*")) {
      return true;
    }
    if (c.compare(want, Qt::CaseInsensitive) == 0) {
      return true;
    }
    if (c.startsWith(want + QLatin1Char('/'), Qt::CaseInsensitive)) {
      return true;
    }
  }
  return false;
}

FolderPolicy folderPolicyFromSettings(const AppSettings& s) {
  FolderPolicy p;
  p.inbox = s.syncInbox;
  p.sent = s.syncSent;
  p.deleted = s.syncDeleted;
  p.extra = parseFolderList(s.syncFolders);
  return p;
}
