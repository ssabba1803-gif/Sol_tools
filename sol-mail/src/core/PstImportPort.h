#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

#include <memory>

#include "core/MailTypes.h"
#include "core/PstTypes.h"

class MailDatabase;

// Read side of Classic Outlook (.pst) used by "PST 불러오기" (Sol Mail v1.3):
// opens a copy of an existing .pst in Outlook and reads mails into the local
// SQLite cache. The original file is never modified.
namespace pstimport {

// Safety cap on collected PST folders. A larger .pst only lists this many
// folders and reports `truncated` so the caller can warn about the gap.
constexpr int kMaxPstFolders = 4000;

struct MailRef {
  QString entryId;
  qint64 receivedMs = 0;
  QString subject;
  qint64 sizeBytes = 0;
};

struct FolderInfo {
  QString path;  // display path, e.g. "받은편지함" or "받은편지함/2024"
  int mailCount = 0;
};

struct Progress {
  QString label;   // folder label shown in the UI
  int foldersDone = 0;
  int foldersTotal = 0;
  int imported = 0;
  int skipped = 0;
  int failed = 0;
  qint64 bytes = 0;  // copied .pst bytes (file copy stage)

  QString text() const;
};

// Abstract COM bridge; Windows implements it, other platforms fail safely.
class PstReadPort {
 public:
  virtual ~PstReadPort() = default;
  virtual bool supported() const = 0;
  virtual pstbackup::Error ensureReady() = 0;
  virtual pstbackup::Error openStore(const QString& pstPath,
                                     QString* storeId) = 0;
  // *truncated becomes true when the PST has more folders than
  // kMaxPstFolders and only the first part of the tree was listed.
  virtual pstbackup::Error listFolders(const QString& storeId,
                                       QVector<FolderInfo>* out,
                                       bool* truncated) = 0;
  virtual pstbackup::Error readMails(const QString& storeId,
                                     const QString& folderPath,
                                     QVector<MailRef>* out) = 0;
  virtual pstbackup::Error readMail(const QString& storeId,
                                    const MailRef& ref, RawMail* out) = 0;
  virtual void closeStore(const QString& storeId) = 0;
};

bool pstImportSupported();
std::unique_ptr<PstReadPort> createReadPort();

// "C:\Mail\Old.pst" -> "Old" (display label for the PST group in the sidebar)
QString pstStem(const QString& pstPath);
// Folder stored in the DB: "PST/<stem>/<pstFolderPath>" (no trailing '/').
QString storeFolder(const QString& stem, const QString& pstFolderPath);
// Every PST folder path ("PST/<stem>") used by the sidebar group.
bool isPstFolder(const QString& folder);
// Stable id of the original .pst (hash of its normalized absolute path), so
// two different PSTs with the same basename never collide.
QString pstSourceId(const QString& pstPath);
// Dedupe key recorded in mails.source_key: pst:<sourceId>:<EntryID>.
QString pstSourceKey(const QString& pstPath, const QString& entryId);

// Upgrade compatibility: builds before the path-hash key used the basename
// only (pst:<stem>:<EntryID>). legacyCheck() looks for such rows once per
// import; ambiguous is true when new-key rows from another same-basename PST
// already exist, so those old rows cannot be attributed safely.
struct LegacyCheck {
  bool hasLegacy = false;
  bool ambiguous = false;
  QString prefix;  // "pst:<stem>:"
};
LegacyCheck legacyCheck(const MailDatabase& db, const QString& stem,
                        const QString& sourceId);
// True when entryId was already imported under the legacy key: it is either
// migrated to newKey (unambiguous) or only skipped (ambiguous).
bool skipOrMigrateLegacy(MailDatabase& db, const LegacyCheck& lc,
                         const QString& stem, const QString& newKey,
                         const QString& entryId);

}  // namespace pstimport
