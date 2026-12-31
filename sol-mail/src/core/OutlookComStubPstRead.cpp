#include <QtGlobal>

#ifndef Q_OS_WIN
#include <memory>

#include "core/PstImportPort.h"
#include "core/PstTypes.h"

// Non-Windows stub: reading a .pst needs Classic Outlook COM on Windows.
// It fails safely and never touches the file.
namespace pstimport {
namespace {

class StubReadPort : public PstReadPort {
 public:
  bool supported() const override { return false; }
  pstbackup::Error ensureReady() override {
    return pstbackup::makeNotRunningError();
  }
  pstbackup::Error openStore(const QString&, QString* storeId) override {
    if (storeId) {
      storeId->clear();
    }
    return pstbackup::makeNotRunningError();
  }
  pstbackup::Error listFolders(const QString&,
                               QVector<FolderInfo>*,
                               bool* truncated) override {
    if (truncated) {
      *truncated = false;
    }
    return pstbackup::makeNotRunningError();
  }
  pstbackup::Error readMails(const QString&, const QString&,
                             QVector<MailRef>*) override {
    return pstbackup::makeNotRunningError();
  }
  pstbackup::Error readMail(const QString&, const MailRef&,
                            RawMail*) override {
    return pstbackup::makeNotRunningError();
  }
  void closeStore(const QString&) override {}
};

}  // namespace

bool pstImportSupported() { return false; }

std::unique_ptr<PstReadPort> createReadPort() {
  return std::make_unique<StubReadPort>();
}

}  // namespace pstimport
#endif
