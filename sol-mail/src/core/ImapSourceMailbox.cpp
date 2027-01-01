#include "core/ImapSource.h"

#include "core/EmlParser.h"
#include "core/ImapClient.h"

namespace {

QString canonicalForFolder(const ImapFolder& f) {
  const QString flags = f.flags.toLower();
  if (flags.contains(QStringLiteral("\\sent"))) {
    return QStringLiteral("Sent");
  }
  if (flags.contains(QStringLiteral("\\trash"))) {
    return QStringLiteral("Deleted");
  }
  return canonicalFolderName(f.name);
}

}  // namespace

QVector<ImapFolder> ImapSource::planFolders(
    const QVector<ImapFolder>& folders, const FolderPolicy& policy) const {
  QVector<ImapFolder> out;
  bool hasInbox = false;
  for (const ImapFolder& f : folders) {
    const QString canon = canonicalForFolder(f);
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

int ImapSource::lastKnownIndex(const QVector<quint32>& all,
                               const QString& mailbox,
                               qint64 uidValidity) const {
  if (!m_seen) {
    return -1;
  }
  for (int i = int(all.size()) - 1; i >= 0; --i) {
    const QString key = imapSourceKey(m_cfg.host, m_cfg.account, mailbox,
                                      uidValidity, all.at(i));
    if (m_seen(key)) {
      return i;
    }
  }
  return -1;
}

QVector<quint32> ImapSource::pickUids(const QVector<quint32>& all,
                                      const QString& mailbox,
                                      qint64 uidValidity) const {
  QVector<quint32> out;
  if (all.isEmpty()) {
    return out;
  }
  const int known = lastKnownIndex(all, mailbox, uidValidity);
  int start = known + 1;
  if (known < 0) {
    const int recent = qBound(1, m_cfg.recentCount, 5000);
    start = qMax(0, int(all.size()) - recent);
  }
  for (int i = start; i < int(all.size()); ++i) {
    out.append(all.at(i));
  }
  return out;
}

bool ImapSource::syncMailbox(ImapClient& client, const ImapFolder& box,
                             FetchResult* res) {
  QString err;
  qint64 uidValidity = 0;
  if (!client.examine(box.rawName, &uidValidity, &err)) {
    res->error = err;
    return false;
  }
  QVector<quint32> all;
  if (!client.uidSearchAll(&all, &err)) {
    res->error = err;
    return false;
  }
  const QVector<quint32> uids =
      pickUids(all, box.rawName, uidValidity);
  const QString folder = canonicalFolderName(box.name);
  int done = 0;
  for (const quint32 uid : uids) {
    if (m_canceled) {
      res->error = QStringLiteral("동기화를 취소했습니다.");
      return false;
    }
    ++done;
    if (m_progress) {
      m_progress(QStringLiteral("네이버 메일 가져오는 중… %1 %2/%3통")
                     .arg(box.name)
                     .arg(done)
                     .arg(uids.size()));
    }
    QByteArray raw;
    const bool fetched = client.uidFetch(uid, &raw, &err);
    if (fetched) {
      const QString key = imapSourceKey(m_cfg.host, m_cfg.account,
                                        box.rawName, uidValidity, uid);
      RawMail mail = eml::Parser::parse(raw, key);
      mail.folder = folder;
      res->mails.append(mail);
      continue;
    }
    // A single rejected message must not stop the whole sync; a broken
    // connection must.
    if (!client.isConnected()) {
      res->error = err;
      return false;
    }
  }
  return true;
}
