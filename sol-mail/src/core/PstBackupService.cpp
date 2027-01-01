#include "core/PstBackupService.h"

#include <QDateTime>
#include <QDir>

#include "core/AppPaths.h"

namespace pstbackup {

QString Report::summary() const {
  if (canceled) {
    const int left = qMax(0, total - copied - skipped - failed);
    return QStringLiteral(
               "PST 백업 취소됨 — 복사 %1통 · 건너뜀 %2통 · 남은 %3통")
        .arg(copied).arg(skipped).arg(left);
  }
  if (!ok) {
    return error.text();
  }
  return QStringLiteral(
             "PST 백업 완료 — 복사 %1통 · 건너뜀 %2통 · 실패 %3통 → %4")
      .arg(copied).arg(skipped).arg(failed).arg(pstPath);
}

QString defaultPstPath() {
  const QString year =
      QDateTime::currentDateTime().toString(QStringLiteral("yyyy"));
  return QDir(apppaths::defaultBackupDir())
      .filePath(QStringLiteral("SolMail_Archive_%1.pst").arg(year));
}

Service::Service(std::unique_ptr<PstPort> port) : m_port(std::move(port)) {}

}  // namespace pstbackup
