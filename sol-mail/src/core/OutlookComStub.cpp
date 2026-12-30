#include <QtGlobal>

#ifndef Q_OS_WIN
#include <memory>

#include "core/OutlookCom.h"
#include "core/PstPort.h"

// Non-Windows stub: the COM adapter can only run on Windows with Classic
// Outlook installed. It fails safely and never touches credentials.
namespace outlookcom {

bool available() { return false; }

bool test(QString* err) {
  if (err) {
    *err = QStringLiteral(
        "Classic Outlook COM 연동은 Windows 전용입니다. "
        "이 환경에서는 '.eml 폴더'를 사용하세요.");
  }
  return false;
}

QVector<RawMail> fetch(qint64 sinceMs, const FolderPolicy& policy,
                       QString* err, ProgressCallback progress) {
  Q_UNUSED(sinceMs);
  Q_UNUSED(policy);
  Q_UNUSED(progress);
  test(err);
  return {};
}

bool openEntry(const QString& entryId, QString* err) {
  Q_UNUSED(entryId);
  if (err) {
    *err = QStringLiteral("Outlook COM 열기는 Windows 전용입니다.");
  }
  return false;
}

}  // namespace outlookcom

namespace pstbackup {
namespace {

// Non-Windows port: the PST backup needs Classic Outlook COM on Windows.
class StubPstPort : public PstPort {
 public:
  bool supported() const override { return false; }
  Error ensureReady() override { return makeNotRunningError(); }
  Error openStore(const QString&, QString* storeId) override {
    if (storeId) {
      storeId->clear();
    }
    return makeNotRunningError();
  }
  Error ensureFolder(const QString&, const QString&,
                     QString* folderId) override {
    if (folderId) {
      folderId->clear();
    }
    return makeNotRunningError();
  }
  Error scanSource(const QString&, ScanResult*) override {
    return makeNotRunningError();
  }
  Error scanExisting(const QString&, QSet<QString>*) override {
    return makeNotRunningError();
  }
  Error copyMail(const MailRef&, const QString&) override {
    return makeNotRunningError();
  }
  void closeStore(const QString&, bool) override {}
};

}  // namespace

bool pstSupported() { return false; }

std::unique_ptr<PstPort> createPort() {
  return std::make_unique<StubPstPort>();
}

}  // namespace pstbackup
#endif
