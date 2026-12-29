#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>

#include "BackupFixture.h"
#include "Check.h"
#include "SampleMails.h"
#include "core/AppSettings.h"

using namespace backupfix;

int runBackupCliTests() {
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  QTemporaryDir tmp3;
  const QString data3 = tmp3.path() + "/data";
  const QString eml3 = tmp3.path() + "/eml";
  const QString bk3 = tmp3.path() + "/backup";
  writeFile(eml3 + "/w.eml", sample::emlWaiting(now), now);
  writeFile(eml3 + "/Sent/s.eml", sample::emlSent(now), now);
  const QString exe = exePath();
  CHECK(QFile::exists(exe));
  QProcess p;
  p.start(exe, {"--backup-now", "--data-dir", data3, "--eml-dir", eml3,
                "--backup-dir", bk3});
  CHECK(p.waitForFinished(15000));
  const QString out = QString::fromUtf8(p.readAllStandardOutput());
  std::cout << "cli1: " << out.trimmed().toStdString() << "\n";
  CHECK(p.exitCode() == 0);
  CHECK(out.contains(QStringLiteral("backup ok: imported=2 skipped=0 "
                                    "exported=2")));
  CHECK(QFile::exists(bk3 + "/db/sol-mail-snapshot.sqlite"));
  p.start(exe, {"--backup-now", "--data-dir", data3, "--eml-dir", eml3,
                "--backup-dir", bk3});
  CHECK(p.waitForFinished(15000));
  const QString out2 = QString::fromUtf8(p.readAllStandardOutput());
  CHECK(p.exitCode() == 0 && out2.contains(QStringLiteral("imported=0")) &&
        out2.contains(QStringLiteral("exported=0")));
  p.start(exe, {"--weekly-cleanup-scan", "--data-dir", data3});
  CHECK(p.waitForFinished(15000));
  const QString out3 = QString::fromUtf8(p.readAllStandardOutput());
  CHECK(p.exitCode() == 0 &&
        out3.contains(QStringLiteral("weekly cleanup scan ok: candidates=")));
  p.start(exe, {"--apply-command", QStringLiteral("백업 새벽 2시로 바꿔 줘"),
                "--data-dir", data3});
  CHECK(p.waitForFinished(15000));
  CHECK(p.exitCode() == 0);
  const AppSettings saved = AppSettings::load(data3 + "/settings.ini");
  CHECK(saved.backupTime == QStringLiteral("02:00"));
  p.start(exe, {"--print-schedule", "--data-dir", data3});
  CHECK(p.waitForFinished(15000));
  const QString out4 = QString::fromUtf8(p.readAllStandardOutput());
  CHECK(p.exitCode() == 0 && out4.contains(QStringLiteral("schtasks")) &&
        out4.contains(QStringLiteral("/ST 02:00")) &&
        out4.contains(QStringLiteral("next_backup=")));
  return 0;
}
