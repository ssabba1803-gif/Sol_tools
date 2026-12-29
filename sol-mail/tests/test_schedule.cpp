#include <QCoreApplication>
#include <QDate>
#include <QDateTime>

#include "Check.h"
#include "core/AppSettings.h"
#include "core/SchedulePhrase.h"
#include "core/SchedulePolicy.h"

namespace {
qint64 ms(int y, int m, int d, int hh, int mm = 0) {
  return QDateTime(QDate(y, m, d), QTime(hh, mm)).toMSecsSinceEpoch();
}
}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  // --- Natural-language schedule phrases ---
  AppSettings s;
  PhraseResult r = applySchedulePhrase(QStringLiteral("백업 새벽 2시로 바꿔 줘"), &s);
  CHECK(r.changed && s.backupTime == QStringLiteral("02:00"));
  CHECK(s.backupPeriod == QStringLiteral("daily"));
  r = applySchedulePhrase(QStringLiteral("백업 평일 오후 11시 30분으로"), &s);
  CHECK(r.changed && s.backupPeriod == QStringLiteral("weekdays") &&
        s.backupTime == QStringLiteral("23:30"));
  r = applySchedulePhrase(QStringLiteral("매주 새벽 3시 백업"), &s);
  CHECK(r.changed && s.backupPeriod == QStringLiteral("weekly") &&
        s.backupTime == QStringLiteral("03:00"));
  r = applySchedulePhrase(QStringLiteral("월요일 정리 6시 30분으로 바꿔"), &s);
  CHECK(r.changed && s.weeklyScanTime == QStringLiteral("06:30") &&
        s.backupTime == QStringLiteral("03:00"));
  r = applySchedulePhrase(QStringLiteral("정리 스캔 자정으로"), &s);
  CHECK(r.changed && s.weeklyScanTime == QStringLiteral("00:00"));
  r = applySchedulePhrase(QStringLiteral("백업 밤 12시로"), &s);
  CHECK(r.changed && s.backupTime == QStringLiteral("00:00"));
  r = applySchedulePhrase(QStringLiteral("백업 폴더 D:\\Backup 으로"), &s);
  CHECK(r.changed && s.backupDir == QStringLiteral("D:\\Backup"));
  r = applySchedulePhrase(QStringLiteral("안녕 반가워"), &s);
  CHECK(!r.changed);

  // --- Schedule due logic (missed midnight catch-up) ---
  AppSettings p;
  p.backupPeriod = QStringLiteral("daily");
  p.backupTime = QStringLiteral("02:00");
  const qint64 now = ms(2026, 12, 30, 1, 0);  // before today's 02:00
  CHECK(schedule::lastDueBefore(p, now) == ms(2026, 12, 29, 2, 0));
  CHECK(schedule::backupDue(p, 0, now));
  CHECK(!schedule::backupDue(p, ms(2026, 12, 29, 3, 0),
                             ms(2026, 12, 30, 1, 0)));
  CHECK(schedule::backupDue(p, ms(2026, 12, 29, 1, 0), now));
  CHECK(schedule::nextBackupAt(p, now) ==
        QDateTime(QDate(2026, 12, 30), QTime(2, 0)).toString(Qt::ISODate));
  CHECK(schedule::nextBackupAt(p, ms(2026, 12, 30, 3, 0)) ==
        QDateTime(QDate(2026, 12, 31), QTime(2, 0)).toString(Qt::ISODate));

  // Weekdays: Sunday 10:00 -> last due was Friday 02:00.
  AppSettings w = p;
  w.backupPeriod = QStringLiteral("weekdays");
  CHECK(schedule::lastDueBefore(w, ms(2026, 12, 27, 10, 0)) ==
        ms(2026, 12, 25, 2, 0));  // Friday
  CHECK(schedule::nextBackupAt(w, ms(2026, 12, 27, 10, 0)) ==
        QDateTime(QDate(2026, 12, 28), QTime(2, 0)).toString(Qt::ISODate));
  // Weekly: Monday only.
  AppSettings wk = p;
  wk.backupPeriod = QStringLiteral("weekly");
  CHECK(schedule::lastDueBefore(wk, ms(2026, 12, 30, 10, 0)) ==
        ms(2026, 12, 28, 2, 0));
  CHECK(schedule::nextBackupAt(wk, ms(2026, 12, 30, 10, 0)) ==
        QDateTime(QDate(2027, 1, 4), QTime(2, 0)).toString(Qt::ISODate));

  // --- Windows Task Scheduler command builders ---
  s.backupPeriod = QStringLiteral("weekly");
  s.backupTime = QStringLiteral("03:00");
  s.weeklyScanTime = QStringLiteral("06:00");
  const QString cmd = schedule::backupSchtasksCommand(s, QStringLiteral(
      "C:\\Tools\\sol-mail.exe"));
  CHECK(cmd.startsWith(QStringLiteral("schtasks /Create /F")));
  CHECK(cmd.contains(QStringLiteral("/TN \"SolMail\\Backup\"")));
  CHECK(cmd.contains(QStringLiteral("--backup-now")));
  CHECK(cmd.contains(QStringLiteral("/SC WEEKLY /D MON /ST 03:00")));
  s.backupPeriod = QStringLiteral("daily");
  s.backupTime = QStringLiteral("00:00");
  const QString daily =
      schedule::backupSchtasksCommand(s, QStringLiteral("x.exe"));
  CHECK(daily.contains(QStringLiteral("/SC DAILY /ST 00:00")));
  s.backupPeriod = QStringLiteral("weekdays");
  const QString wd =
      schedule::backupSchtasksCommand(s, QStringLiteral("x.exe"));
  CHECK(wd.contains(QStringLiteral("/D MON,TUE,WED,THU,FRI")));
  const QString scan =
      schedule::weeklySchtasksCommand(s, QStringLiteral("x.exe"));
  CHECK(scan.contains(QStringLiteral("SolMail\\WeeklyScan")));
  CHECK(scan.contains(QStringLiteral("--weekly-cleanup-scan")));
  CHECK(scan.contains(QStringLiteral("/SC WEEKLY /D MON /ST 06:00")));
#ifndef Q_OS_WIN
  QString msg;
  CHECK(!schedule::applyWindowsTasks(s, QStringLiteral("sol-mail"), &msg));
  CHECK(msg.contains(QStringLiteral("Windows")) &&
        msg.contains(QStringLiteral("--backup-now")));
#endif
  return finishTest("sol_schedule_tests");
}
