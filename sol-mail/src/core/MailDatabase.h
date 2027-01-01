#pragma once

#include <QHash>
#include <QPair>
#include <QString>
#include <QVector>

#include "core/MailTypes.h"

struct sqlite3;

struct BlobRow {
  QString sha256;
  QString relPath;
  qint64 sizeBytes = 0;
  qint64 origSize = 0;
  bool compressed = false;
};

struct AttachmentGroup {
  QString sha256;
  QString name;
  QString relPath;
  qint64 sizeBytes = 0;
  QVector<MailRow> mails;
};

// Local SQLite + FTS5 mail cache. All reads/searches are served locally;
// the database is the single source of truth for classification, backup
// state and cleanup candidates.
class MailDatabase {
 public:
  MailDatabase();
  ~MailDatabase();
  MailDatabase(const MailDatabase&) = delete;
  MailDatabase& operator=(const MailDatabase&) = delete;

  bool open(const QString& path, QString* err = nullptr);
  void close();
  bool isOpen() const { return m_db != nullptr; }
  QString lastError() const { return m_err; }
  bool exec(const QString& sql);
  bool begin();
  bool commit();
  bool rollback();

  QString meta(const QString& key, const QString& def = QString()) const;
  bool setMeta(const QString& key, const QString& value);

  bool hasSourceKey(const QString& key) const;
  // PST key upgrade helpers (legacy pst:<stem>:<EntryID> -> path-hash key).
  int countSourceKeyPrefix(const QString& prefix) const;
  bool pstOtherSourceUnder(const QString& stem, const QString& sourceId) const;
  bool renameSourceKey(const QString& oldKey, const QString& newKey);
  // Best-effort WAL TRUNCATE checkpoint after a delete so secure_delete-zeroed
  // frames do not linger in the -wal file. Returns false (and records the
  // reason in lastError()) when TRUNCATE fails and PASSIVE was tried instead.
  bool compactAfterDelete();
  qint64 insertMail(const RawMail& m, int attachCount, qint64 importedAt);
  void setFts(qint64 id, const RawMail& m, const QStringList& attachNames);
  MailDetail getMail(qint64 id) const;
  QVector<MailRow> listMails(const MailQuery& q) const;
  QVector<MailRow> pendingBackupMails(int limit = 500) const;
  QVector<MailRow> pendingBackupMailsAfter(qint64 afterSentAt,
                                           qint64 afterId,
                                           int limit) const;
  int countPendingBackupMails() const;
  void markBackedUp(const QVector<qint64>& ids);
  void updateClassification(qint64 id, const Classification& c, int aiState);
  void setAiState(qint64 id, int aiState);
  void setPinned(qint64 id, bool pinned);
  bool deleteMail(qint64 id);
  int countMails() const;
  QHash<QString, int> folderCounts() const;
  QHash<int, int> priorityCounts() const;
  QVector<MailRow> rowsOlderThan(qint64 cutoffMs) const;

  bool blobExists(const QString& sha) const;
  BlobRow blob(const QString& sha) const;
  bool insertBlob(const QString& sha, const QString& relPath, qint64 origSize,
                  qint64 now);
  bool updateBlobCompressed(const QString& sha, const QString& newRel,
                            qint64 newSize);
  void deleteBlobRow(const QString& sha);
  bool insertMailAttachment(qint64 mailId, const QString& sha,
                            const RawAttachment& a);
  QVector<AttachmentRow> attachmentsFor(qint64 mailId) const;
  QVector<QPair<QString, QString>> orphanBlobs() const;
  int countBlobs() const;
  int countAttachmentLinks() const;
  QVector<AttachmentGroup> duplicateAttachmentGroups() const;
  QVector<AttachmentGroup> largeAttachmentGroups(qint64 minBytes,
                                                 qint64 olderThanMs) const;
  QVector<AttachmentGroup> allBlobGroups() const;

  void replacePendingCandidates(const QVector<CleanupCandidate>& cands,
                                qint64 now);
  QVector<CleanupCandidate> pendingCandidates() const;
  int pendingCandidateCount() const;
  CleanupCandidate candidate(qint64 id) const;
  void setCandidateStatus(qint64 id, const QString& status);
  bool setCandidateStatusIfPending(qint64 id, const QString& status);
  bool mailCleanupEligible(qint64 id) const;
  QVector<QString> attachmentShasForMails(const QVector<qint64>& ids) const;
  bool blobHasLinks(const QString& sha) const;
  bool detachAttachment(qint64 mailId, const QString& sha);

  bool vacuumInto(const QString& destPath, QString* err = nullptr);

  // v1.3 read/unread state (읽은 메일 어둡게). Returns true if it flipped.
  bool markRead(qint64 id, qint64 nowMs = 0);
  bool migrateReadState();
  // v1.4 organize (local DB only; Outlook server mail is never modified).
  int moveToFolder(const QVector<qint64>& ids, const QString& folder);
  int setReadState(const QVector<qint64>& ids, bool read, qint64 nowMs = 0);
  // checkpoints the WAL after a delete; when that cannot finish, the warning
  // is logged and (if given) returned through checkpointWarning.
  int deleteMails(const QVector<qint64>& ids,
                  QString* checkpointWarning = nullptr);
  // v1.5 flagged (follow-up flag) with old-DB migration.
  bool migrateFlagged();
  bool setFlagged(qint64 id, bool flagged);
  int setFlaggedState(const QVector<qint64>& ids, bool flagged);
  int countFlagged() const;
  int countUnread() const;

 private:
  bool runSchema();
  void setErr(const QString& msg) const;
  sqlite3* m_db = nullptr;
  mutable QString m_err;
};
