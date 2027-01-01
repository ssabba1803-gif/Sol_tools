#pragma once

#include <QHash>
#include <QSet>
#include <QStringList>
#include <QThread>
#include <QVector>

#include "core/PstPort.h"

// In-memory Classic Outlook COM stand-in for cross-platform tests.
class FakePstPort : public pstbackup::PstPort {
 public:
  QHash<QString, QVector<pstbackup::MailRef>> source;
  QHash<QString, QSet<QString>> dest;
  QSet<QString> mounted;
  QStringList calls;
  pstbackup::Error readyError;
  pstbackup::Error openError;
  pstbackup::Error folderError;
  pstbackup::Error scanError;
  pstbackup::Error copyError;
  int diskFullOnCopy = -1;  // 1-based copy index that hits disk full
  int copySleepMs = 0;      // optional slowdown for UI cancel tests
  int copyCalls = 0;
  bool keepMounted = true;
  bool removed = false;
  bool createdStore = false;  // simulate a freshly created empty PST
  QString openedPath;

  bool supported() const override { return true; }

  pstbackup::Error ensureReady() override {
    calls << QStringLiteral("ready");
    return readyError;
  }

  pstbackup::Error openStore(const QString& pstPath,
                             QString* storeId) override {
    calls << QStringLiteral("open");
    openedPath = pstPath;
    if (!openError.ok()) {
      return openError;
    }
    mounted.insert(pstPath);
    if (storeId) {
      *storeId = QStringLiteral("root");
    }
    return pstbackup::Error();
  }

  bool storeWasCreated() const override { return createdStore; }
  bool willCreateStore(const QString&) const override { return createdStore; }

  pstbackup::Error ensureFolder(const QString&, const QString& name,
                                QString* folderId) override {
    calls << QStringLiteral("folder:") + name;
    if (!folderError.ok()) {
      return folderError;
    }
    if (folderId) {
      *folderId = QStringLiteral("f:") + name;
    }
    return pstbackup::Error();
  }

  pstbackup::Error scanSource(const QString& scope,
                              pstbackup::ScanResult* out) override {
    calls << QStringLiteral("scan:") + scope;
    if (!scanError.ok()) {
      return scanError;
    }
    out->mails = source.value(scope);
    out->totalBytes = 0;
    for (const pstbackup::MailRef& m : out->mails) {
      out->totalBytes += m.sizeBytes;
    }
    return pstbackup::Error();
  }

  pstbackup::Error scanExisting(const QString& folderId,
                                QSet<QString>* keys) override {
    keys->unite(dest.value(folderId));
    return pstbackup::Error();
  }

  pstbackup::Error copyMail(const pstbackup::MailRef& mail,
                            const QString& folderId) override {
    ++copyCalls;
    if (copySleepMs > 0) {
      QThread::msleep(static_cast<unsigned long>(copySleepMs));
    }
    if (diskFullOnCopy > 0 && copyCalls == diskFullOnCopy) {
      return pstbackup::makeDiskFullError(-1, -1);
    }
    if (!copyError.ok()) {
      return copyError;
    }
    dest[folderId].insert(pstbackup::mailKey(mail));
    return pstbackup::Error();
  }

  void closeStore(const QString&, bool keep) override {
    keepMounted = keep;
    if (!keep) {
      removed = true;
    }
    calls << QStringLiteral("close");
  }
};

inline pstbackup::MailRef makeMail(const QString& entry, const QString& mid,
                                   qint64 ms, const QString& subj,
                                   qint64 size = 1024) {
  pstbackup::MailRef m;
  m.entryId = entry;
  m.messageId = mid;
  m.receivedMs = ms;
  m.subject = subj;
  m.sizeBytes = size;
  return m;
}
