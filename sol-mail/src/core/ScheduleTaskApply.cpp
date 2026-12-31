#include "core/SchedulePolicy.h"

#include <QProcess>
#include <QStringList>
#include <QTime>

namespace schedule {
namespace {

#ifdef Q_OS_WIN
QTime parseTime(const QString& text, const QTime& fallback) {
  const QTime t = QTime::fromString(text.trimmed(), QStringLiteral("HH:mm"));
  return t.isValid() ? t : fallback;
}

// schtasks를 동기 실행하고 종료 코드까지 확인한다(startDetached 성공 오보 제거).
bool runSchtasks(const QStringList& args, QString* reason) {
  QProcess p;
  p.start(QStringLiteral("schtasks"), args);
  if (!p.waitForStarted(10000)) {
    *reason = QStringLiteral("schtasks를 시작하지 못했습니다");
    return false;
  }
  if (!p.waitForFinished(30000)) {
    p.kill();
    p.waitForFinished(2000);
    *reason = QStringLiteral("schtasks 응답 시간 초과");
    return false;
  }
  const int code = p.exitCode();
  if (p.exitStatus() != QProcess::NormalExit || code != 0) {
    QString detail = QString::fromLocal8Bit(p.readAllStandardError()).trimmed();
    detail = detail.isEmpty()
                 ? QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed()
                 : detail;
    *reason = detail.isEmpty()
                  ? QStringLiteral("종료 코드 %1").arg(code)
                  : QStringLiteral("종료 코드 %1 — %2").arg(code).arg(detail);
    return false;
  }
  return true;
}

QString failDetail(bool ok1, const QString& why1, bool ok2,
                   const QString& why2) {
  QStringList fails;
  if (!ok1) {
    fails << QStringLiteral("Backup: ") + why1;
  }
  if (!ok2) {
    fails << QStringLiteral("WeeklyScan: ") + why2;
  }
  return fails.join(QStringLiteral(" / "));
}
#endif

}  // namespace

bool applyWindowsTasks(const AppSettings& s, const QString& exePath,
                       QString* msg) {
  const QString backupCmd = backupSchtasksCommand(s, exePath);
  const QString scanCmd = weeklySchtasksCommand(s, exePath);
#ifdef Q_OS_WIN
  const QString trBackup =
      QStringLiteral("\"%1\" --backup-now").arg(exePath);
  const QString trScan =
      QStringLiteral("\"%1\" --weekly-cleanup-scan").arg(exePath);
  const QTime bt = parseTime(s.backupTime, QTime(0, 0));
  const QString st = bt.toString(QStringLiteral("HH:mm"));
  QStringList scArgs{QStringLiteral("/Create"), QStringLiteral("/F"),
                     QStringLiteral("/TN"), QStringLiteral("SolMail\\Backup"),
                     QStringLiteral("/TR"), trBackup};
  if (s.backupPeriod == QStringLiteral("weekdays")) {
    scArgs << QStringLiteral("/SC") << QStringLiteral("WEEKLY")
           << QStringLiteral("/D") << QStringLiteral("MON,TUE,WED,THU,FRI");
  } else if (s.backupPeriod == QStringLiteral("weekly")) {
    scArgs << QStringLiteral("/SC") << QStringLiteral("WEEKLY")
           << QStringLiteral("/D") << QStringLiteral("MON");
  } else {
    scArgs << QStringLiteral("/SC") << QStringLiteral("DAILY");
  }
  scArgs << QStringLiteral("/ST") << st;
  const QTime wt = parseTime(s.weeklyScanTime, QTime(6, 0));
  const QStringList scanArgs{
      QStringLiteral("/Create"), QStringLiteral("/F"), QStringLiteral("/TN"),
      QStringLiteral("SolMail\\WeeklyScan"), QStringLiteral("/TR"), trScan,
      QStringLiteral("/SC"), QStringLiteral("WEEKLY"), QStringLiteral("/D"),
      QStringLiteral("MON"), QStringLiteral("/ST"),
      wt.toString(QStringLiteral("HH:mm"))};
  QString why1;
  QString why2;
  const bool ok1 = runSchtasks(scArgs, &why1);
  const bool ok2 = runSchtasks(scanArgs, &why2);
  if (msg) {
    *msg = (ok1 && ok2)
               ? QStringLiteral("Windows 작업 스케줄러에 등록했습니다.")
               : QStringLiteral("schtasks 등록에 실패했습니다 — ") +
                     failDetail(ok1, why1, ok2, why2);
  }
  return ok1 && ok2;
#else
  if (msg) {
    *msg = QStringLiteral(
               "Windows 작업 스케줄러는 Windows에서만 등록됩니다.\n") +
           backupCmd + QStringLiteral("\n") + scanCmd;
  }
  return false;
#endif
}

}  // namespace schedule
