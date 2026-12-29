#include "core/SchedulePolicy.h"

#include <QDateTime>
#include <QProcess>
#include <QTime>
#include <QTimeZone>

namespace schedule {
namespace {

QTime parseTime(const QString& text, const QTime& fallback) {
  const QTime t = QTime::fromString(text.trimmed(), QStringLiteral("HH:mm"));
  return t.isValid() ? t : fallback;
}

bool dayAllowed(const AppSettings& s, const QDate& d) {
  const int dow = d.dayOfWeek();  // 1=Mon .. 7=Sun
  if (s.backupPeriod == QStringLiteral("weekdays")) {
    return dow >= 1 && dow <= 5;
  }
  if (s.backupPeriod == QStringLiteral("weekly")) {
    return dow == 1;
  }
  return true;
}

QDateTime atTime(const QDate& d, const QTime& t) {
  return QDateTime(d, t, QTimeZone::LocalTime);
}

}  // namespace

qint64 lastDueBefore(const AppSettings& s, qint64 nowMs) {
  const QDateTime now = QDateTime::fromMSecsSinceEpoch(nowMs);
  const QTime t = parseTime(s.backupTime, QTime(0, 0));
  for (int back = 0; back <= 8; ++back) {
    const QDate d = now.date().addDays(-back);
    if (!dayAllowed(s, d)) {
      continue;
    }
    const QDateTime cand = atTime(d, t);
    if (cand.toMSecsSinceEpoch() <= nowMs) {
      return cand.toMSecsSinceEpoch();
    }
  }
  return 0;
}

bool backupDue(const AppSettings& s, qint64 lastBackupMs, qint64 nowMs) {
  const qint64 due = lastDueBefore(s, nowMs);
  return due > 0 && due > lastBackupMs;
}

QString nextBackupAt(const AppSettings& s, qint64 fromMs) {
  const QDateTime from = QDateTime::fromMSecsSinceEpoch(fromMs);
  const QTime t = parseTime(s.backupTime, QTime(0, 0));
  for (int fwd = 0; fwd <= 8; ++fwd) {
    const QDate d = from.date().addDays(fwd);
    if (!dayAllowed(s, d)) {
      continue;
    }
    const QDateTime cand = atTime(d, t);
    if (cand.toMSecsSinceEpoch() > fromMs) {
      return cand.toString(Qt::ISODate);
    }
  }
  return QString();
}

QString backupSchtasksCommand(const AppSettings& s, const QString& exePath) {
  const QTime t = parseTime(s.backupTime, QTime(0, 0));
  const QString st = t.toString(QStringLiteral("HH:mm"));
  QString schedule = QStringLiteral("/SC DAILY /ST ") + st;
  if (s.backupPeriod == QStringLiteral("weekdays")) {
    schedule = QStringLiteral("/SC WEEKLY /D MON,TUE,WED,THU,FRI /ST ") + st;
  }
  if (s.backupPeriod == QStringLiteral("weekly")) {
    schedule = QStringLiteral("/SC WEEKLY /D MON /ST ") + st;
  }
  return QStringLiteral("schtasks /Create /F /TN \"SolMail\\Backup\" /TR "
                        "\"\\\"%1\\\" --backup-now\" ")
             .arg(exePath) +
         schedule;
}

QString weeklySchtasksCommand(const AppSettings& s, const QString& exePath) {
  const QTime t = parseTime(s.weeklyScanTime, QTime(6, 0));
  return QStringLiteral("schtasks /Create /F /TN \"SolMail\\WeeklyScan\" /TR "
                        "\"\\\"%1\\\" --weekly-cleanup-scan\" "
                        "/SC WEEKLY /D MON /ST %2")
      .arg(exePath, t.toString(QStringLiteral("HH:mm")));
}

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
  const bool ok1 =
      QProcess::startDetached(QStringLiteral("schtasks"), scArgs);
  const bool ok2 =
      QProcess::startDetached(QStringLiteral("schtasks"), scanArgs);
  if (msg) {
    *msg = (ok1 && ok2)
               ? QStringLiteral("Windows 작업 스케줄러에 등록했습니다.")
               : QStringLiteral("schtasks 실행에 실패했습니다.");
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
