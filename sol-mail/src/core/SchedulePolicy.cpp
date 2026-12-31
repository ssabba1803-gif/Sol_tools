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

}  // namespace schedule
