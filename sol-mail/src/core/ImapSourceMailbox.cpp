#include "core/ImapSource.h"

#include "core/EmlParser.h"
#include "core/ImapClient.h"

QString imapCanonicalFolder(const ImapFolder& f) {
  const QString flags = f.flags.toLower();
  if (flags.contains(QStringLiteral("\\sent"))) {
    return QStringLiteral("Sent");
  }
  if (flags.contains(QStringLiteral("\\trash"))) {
    return QStringLiteral("Deleted");
  }
  return canonicalFolderName(f.name);
}

bool imapFolderUnselectable(const ImapFolder& f) {
  const QString flags = f.flags.toLower();
  return flags.contains(QStringLiteral("\\noselect")) ||
         flags.contains(QStringLiteral("\\nonexistent"));
}

QVector<ImapFolder> ImapSource::planFolders(
    const QVector<ImapFolder>& folders, const FolderPolicy& policy) const {
  QVector<ImapFolder> out;
  bool hasInbox = false;
  for (const ImapFolder& f : folders) {
    if (imapFolderUnselectable(f)) {
      continue;
    }
    const QString canon = imapCanonicalFolder(f);
    if (!folderIncluded(policy, canon)) {
      continue;
    }
    if (canon == QStringLiteral("INBOX")) {
      hasInbox = true;
    }
    out.append(f);
  }
  if (policy.inbox && !hasInbox) {
    ImapFolder inbox;
    inbox.rawName = QStringLiteral("INBOX");
    inbox.name = QStringLiteral("INBOX");
    out.prepend(inbox);
  }
  return out;
}

// Oldest seen UID inside the candidate window. A UID that failed to FETCH
// earlier is still unseen, so the scan starts there and retries the gap.
int ImapSource::firstSeenIndex(const QVector<quint32>& all, int start,
                               const QString& mailbox,
                               qint64 uidValidity) const {
  if (!m_seen) {
    return start;
  }
  for (int i = start; i < int(all.size()); ++i) {
    const QString key = imapSourceKey(m_cfg.host, m_cfg.account, mailbox,
                                      uidValidity, all.at(i));
    if (m_seen(key)) {
      return i;
    }
  }
  return start;
}

QVector<quint32> ImapSource::pickUids(const QVector<quint32>& all,
                                      const QString& mailbox,
                                      qint64 uidValidity) {
  QVector<quint32> out;
  if (all.isEmpty()) {
    return out;
  }
  const QSet<quint32> retry = m_failed.value(failedKey(mailbox, uidValidity));
  const int recent = qBound(1, m_cfg.recentCount, 5000);
  const int window = qMax(0, int(all.size()) - recent);
  const int start = firstSeenIndex(all, window, mailbox, uidValidity);
  // Failed-FETCH UIDs stay on the per-folder retry list even after they
  // slide out of the recent window, so they are always requested again.
  for (int i = 0; i < int(all.size()); ++i) {
    const quint32 uid = all.at(i);
    if (i < start && !retry.contains(uid)) {
      continue;
    }
    const QString key = imapSourceKey(m_cfg.host, m_cfg.account, mailbox,
                                      uidValidity, uid);
    if (m_seen && m_seen(key)) {
      continue;
    }
    out.append(uid);
  }
  return out;
}
