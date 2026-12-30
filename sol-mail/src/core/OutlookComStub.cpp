#include <QtGlobal>

#ifndef Q_OS_WIN
#include "core/OutlookCom.h"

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
#endif
