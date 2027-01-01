#pragma once

#include <atomic>
#include <utility>

#include "core/ImapConfig.h"
#include "core/ImapParse.h"
#include "core/MailSource.h"

class ImapClient;

// Folder-name mapping shared by folder planning and sync: server SPECIAL-USE
// flags (\Sent, \Trash) win over the display name.
QString imapCanonicalFolder(const ImapFolder& f);
// \Noselect / \NonExistent containers cannot be EXAMINEd and hold no mail.
bool imapFolderUnselectable(const ImapFolder& f);

// Naver Mail source: read-only IMAP sync (EXAMINE + BODY.PEEK[]). Mails are
// parsed through the existing .eml Parser so every P0 protection is kept.
class ImapSource : public IMailSource {
 public:
  explicit ImapSource(const ImapConfig& cfg);
  QString kind() const override { return QStringLiteral("naver_imap"); }
  QString displayName() const override;
  bool testConnection(QString* err) override;
  FetchResult fetchSince(qint64 sinceMs, const FolderPolicy& policy) override;
  void setSeenFilter(SeenFn fn) override { m_seen = std::move(fn); }
  void setProgress(ProgressCallback cb) override { m_progress = std::move(cb); }
  void cancel() override { m_canceled = true; }
  int syncedFolders() const { return m_syncedFolders; }

 private:
  QVector<ImapFolder> planFolders(const QVector<ImapFolder>& folders,
                                  const FolderPolicy& policy) const;
  QVector<quint32> pickUids(const QVector<quint32>& all,
                            const QString& mailbox, qint64 uidValidity) const;
  int firstSeenIndex(const QVector<quint32>& all, int start,
                     const QString& mailbox, qint64 uidValidity) const;
  bool syncMailbox(ImapClient& client, const ImapFolder& box,
                   FetchResult* res);
  ImapConfig m_cfg;
  SeenFn m_seen;
  ProgressCallback m_progress;
  std::atomic<bool> m_canceled{false};
  int m_syncedFolders = 0;
};
