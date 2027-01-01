#include "core/ImapSource.h"

#include "core/ErrorUtil.h"
#include "core/ImapClient.h"

ImapSource::ImapSource(const ImapConfig& cfg) : m_cfg(cfg) {}

QString ImapSource::displayName() const {
  return QStringLiteral("네이버 메일 (IMAP 읽기 전용)");
}

bool ImapSource::testConnection(QString* err) {
  m_canceled = false;
  ImapClient client(m_cfg, false);
  if (!client.connectToServer(err)) {
    return false;
  }
  if (!client.login(err)) {
    client.logout();
    return false;
  }
  qint64 uidValidity = 0;
  const bool ok =
      client.examine(QStringLiteral("INBOX"), &uidValidity, err);
  client.logout();
  return ok;
}

FetchResult ImapSource::fetchSince(qint64 sinceMs,
                                   const FolderPolicy& policy) {
  Q_UNUSED(sinceMs);
  m_canceled = false;
  FetchResult res;
  QString err;
  if (!imapConfigValid(m_cfg, &err)) {
    res.error = err;
    return res;
  }
  ImapClient client(m_cfg, false);
  if (!client.connectToServer(&err)) {
    res.error = err;
    return res;
  }
  if (!client.login(&err)) {
    client.logout();
    res.error = err;
    return res;
  }
  QVector<ImapFolder> folders;
  if (!client.list(&folders, &err)) {
    client.logout();
    res.error = err;
    return res;
  }
  const QVector<ImapFolder> plan = planFolders(folders, policy);
  m_syncedFolders = int(plan.size());
  for (const ImapFolder& box : plan) {
    if (m_canceled) {
      client.logout();
      res.error = QStringLiteral("동기화를 취소했습니다.");
      return res;
    }
    if (!syncMailbox(client, box, &res)) {
      client.logout();
      return res;
    }
  }
  client.logout();
  return res;
}
