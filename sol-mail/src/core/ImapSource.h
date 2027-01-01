#pragma once

#include <QHash>
#include <QSet>
#include <atomic>
#include <utility>

#include "core/ImapConfig.h"
#include "core/ImapParse.h"
#include "core/MailSource.h"

class ImapClient;
class MailDatabase;

// Folder-name mapping shared by folder planning and sync: server SPECIAL-USE
// flags (\Sent, \Trash) win over the display name.
QString imapCanonicalFolder(const ImapFolder& f);
// \Noselect / \NonExistent containers cannot be EXAMINEd and hold no mail.
bool imapFolderUnselectable(const ImapFolder& f);

// DB-meta key + value codec for the failed-UID retry list (folder scoped).
QString imapRetryMetaKey(const QString& host, const QString& account,
                         const QString& mailbox);
QString imapRetryEncode(qint64 uidValidity, const QStringList& uids);
QStringList imapRetryDecode(const QString& value, qint64 uidValidity);
// Re-inserts UIDs whose local import/commit failed into the persisted retry
// list so the next sync fetches them again even outside the recent window.
// Returns false when the retry list could not be written to the DB meta.
bool imapRetryReadd(MailDatabase& db, const QVector<ImapUidOrigin>& origins,
                    const QVector<int>& indexes);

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
  void setFailedUidStore(FailedUidLoadFn load,
                         FailedUidSaveFn save) override;
  void cancel() override { m_canceled = true; }
  int syncedFolders() const { return m_syncedFolders; }
  int failedUidCount(const QString& mailbox, qint64 uidValidity) const;

 private:
  QVector<ImapFolder> planFolders(const QVector<ImapFolder>& folders,
                                   const FolderPolicy& policy) const;
  QVector<quint32> pickUids(const QVector<quint32>& all,
                            const QString& mailbox, qint64 uidValidity);
  int firstSeenIndex(const QVector<quint32>& all, int start,
                     const QString& mailbox, qint64 uidValidity) const;
  bool syncMailbox(ImapClient& client, const ImapFolder& box,
                   FetchResult* res);
  static QString failedKey(const QString& mailbox, qint64 uidValidity);
  void loadFailed(const QString& mailbox, qint64 uidValidity);
  void saveFailed(const QString& mailbox, qint64 uidValidity);
  void addFailed(const QString& mailbox, qint64 uidValidity, quint32 uid);
  void clearFailed(const QString& mailbox, qint64 uidValidity, quint32 uid);
  void pruneFailed(const QString& mailbox, qint64 uidValidity,
                   const QVector<quint32>& all);
  ImapConfig m_cfg;
  SeenFn m_seen;
  ProgressCallback m_progress;
  std::atomic<bool> m_canceled{false};
  int m_syncedFolders = 0;
  QHash<QString, QSet<quint32>> m_failed;
  FailedUidLoadFn m_loadFailed;
  FailedUidSaveFn m_saveFailed;
};
