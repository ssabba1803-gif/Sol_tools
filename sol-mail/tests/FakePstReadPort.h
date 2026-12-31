#pragma once

#include <QFile>
#include <QHash>
#include <QStringList>
#include <QThread>
#include <QVector>

#include <functional>

#include "core/PstImportPort.h"

// In-memory stand-in for the Classic Outlook .pst reader (cross-platform
// tests): folders hold mails, readMail returns a RawMail for each ref.
class FakePstReadPort : public pstimport::PstReadPort {
 public:
  QHash<QString, QVector<pstimport::MailRef>> folders;
  QStringList folderOrder;
  QStringList calls;
  pstbackup::Error readyError;
  pstbackup::Error openError;
  pstbackup::Error listError;
  pstbackup::Error readMailError;
  bool truncatedResult = false;
  QString storeIdValue = QStringLiteral("root");
  QString listedStoreId;
  QString readMailsStoreId;
  QString readMailStoreId;
  std::function<pstbackup::Error(const pstimport::MailRef&)> readMailHook;
  int copySleepMs = 0;
  bool opened = false;
  bool closed = false;
  QString openedPath;
  int readMailCalls = 0;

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
    opened = true;
    if (storeId) {
      *storeId = storeIdValue;
    }
    return pstbackup::Error();
  }

  pstbackup::Error listFolders(const QString& storeId,
                               QVector<pstimport::FolderInfo>* out,
                               bool* truncated) override {
    calls << QStringLiteral("list");
    listedStoreId = storeId;
    if (truncated) {
      *truncated = false;
    }
    if (!listError.ok()) {
      return listError;
    }
    if (truncated) {
      *truncated = truncatedResult;
    }
    const QStringList order =
        folderOrder.isEmpty() ? folderKeys() : folderOrder;
    for (const QString& path : order) {
      pstimport::FolderInfo info;
      info.path = path;
      info.mailCount = int(folders.value(path).size());
      out->append(info);
    }
    return pstbackup::Error();
  }

  pstbackup::Error readMails(const QString& storeId,
                             const QString& folderPath,
                             QVector<pstimport::MailRef>* out) override {
    readMailsStoreId = storeId;
    out->append(folders.value(folderPath));
    return pstbackup::Error();
  }

  pstbackup::Error readMail(const QString& storeId,
                            const pstimport::MailRef& ref,
                            RawMail* out) override {
    readMailStoreId = storeId;
    ++readMailCalls;
    if (copySleepMs > 0) {
      QThread::msleep(static_cast<unsigned long>(copySleepMs));
    }
    const pstbackup::Error hookErr =
        readMailHook ? readMailHook(ref) : pstbackup::Error();
    if (!hookErr.ok()) {
      return hookErr;
    }
    if (!readMailError.ok()) {
      return readMailError;
    }
    out->subject = ref.subject;
    out->messageId = QStringLiteral("<%1@fake>").arg(ref.entryId);
    out->fromName = QStringLiteral("김과장");
    out->fromAddr = QStringLiteral("kim@corp.com");
    out->to = QStringList{QStringLiteral("나 <me@corp.com>")};
    out->bodyHtml = QStringLiteral("<p>PST 본문</p>");
    out->bodyText = QStringLiteral("PST 본문");
    return pstbackup::Error();
  }

  void closeStore(const QString&) override {
    closed = true;
    calls << QStringLiteral("close");
  }

 private:
  QStringList folderKeys() const {
    QStringList keys = folders.keys();
    keys.sort();
    return keys;
  }
};

inline pstimport::MailRef fakeRef(const QString& entry, const QString& subject,
                                  qint64 receivedMs = 1000) {
  pstimport::MailRef r;
  r.entryId = entry;
  r.subject = subject;
  r.receivedMs = receivedMs;
  r.sizeBytes = 2048;
  return r;
}
