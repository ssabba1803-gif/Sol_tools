#pragma once

#include <QFileInfo>
#include <QSet>
#include <QString>

#include <memory>

#include "core/PstTypes.h"

namespace pstbackup {

// Abstract bridge between the cross-platform backup algorithm and the
// Classic Outlook COM API. Windows implements it with COM, other platforms
// and tests provide a stub or fake.
class PstPort {
 public:
  virtual ~PstPort() = default;
  virtual bool supported() const = 0;  // Classic Outlook usable on this OS
  virtual Error ensureReady() = 0;     // Outlook running & COM session?
  virtual Error openStore(const QString& pstPath, QString* storeId) = 0;
  // True when openStore() is expected to create a brand-new (empty) .pst;
  // the caller can then invalidate a stale sidecar journal BEFORE creation.
  virtual bool willCreateStore(const QString& pstPath) const {
    return !QFileInfo::exists(pstPath);
  }
  // True when the last openStore() created a brand-new (empty) .pst file,
  // so the caller knows a leftover journal belongs to a previous PST.
  virtual bool storeWasCreated() const { return false; }
  virtual Error ensureFolder(const QString& storeId, const QString& name,
                             QString* folderId) = 0;
  virtual Error scanSource(const QString& scope, ScanResult* out) = 0;
  virtual Error scanExisting(const QString& folderId,
                             QSet<QString>* keys) = 0;
  virtual Error copyMail(const MailRef& mail, const QString& folderId) = 0;
  virtual void closeStore(const QString& storeId, bool keepMounted) = 0;
};

// Implemented in OutlookComWinPst.cpp (Windows) and OutlookComStub.cpp.
bool pstSupported();
std::unique_ptr<PstPort> createPort();

}  // namespace pstbackup
