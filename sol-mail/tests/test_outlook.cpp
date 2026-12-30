#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QStringList>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>

#include "BackupFixture.h"
#include "Check.h"
#include "SampleMails.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/BackupService.h"
#include "core/MailDatabase.h"
#include "core/MailSourceFactory.h"
#include "core/OutlookFetchPolicy.h"
#include "ui/MainWindow.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  // Classic Outlook COM kind ("com" + "outlook_com" alias).
  CHECK(isOutlookComKind(QStringLiteral("com")));
  CHECK(isOutlookComKind(QStringLiteral("outlook_com")));
  CHECK(!isOutlookComKind(QStringLiteral("eml")));
  // First sync cap (latest 500 per folder) + incremental limit + progress.
  CHECK(kOutlookFirstSyncMax == 500);
  CHECK(outlookFolderLimit(0, 1200) == 500);
  CHECK(outlookFolderLimit(0, 120) == 120);
  CHECK(outlookFolderLimit(0, 0) == 0);
  CHECK(outlookFolderLimit(1000, 1200) == 1200);
  CHECK(outlookProgressText(QStringLiteral("INBOX"), 120, 500) ==
        QStringLiteral("받은편지함 120 / 500통 읽는 중…"));
  CHECK(outlookProgressText(QStringLiteral("Sent"), 5, 5) ==
        QStringLiteral("보낸편지함 5 / 5통 읽는 중…"));

  // BackupService reports progress stages.
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString data = tmp.path() + "/data";
  QDir().mkpath(data);
  const QString emlDir = tmp.path() + "/eml";
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  backupfix::writeFile(emlDir + "/a.eml", sample::emlImportant(now - 3000),
                       now);
  AppSettings s;
  s.sourceKind = QStringLiteral("eml");
  s.emlFolder = emlDir;
  s.backupDir = tmp.path() + "/backup";
  MailDatabase db;
  QString err;
  CHECK(db.open(data + "/sol-mail.db", &err));
  QStringList msgs;
  BackupService svc(db, s, data);
  svc.setProgress([&msgs](const QString& m) { msgs.append(m); });
  const BackupReport rep = svc.runBackupNow(now);
  CHECK(rep.ok && rep.imported == 1);
  CHECK(msgs.contains(QStringLiteral("백업 중… 1 / 1통")));
  CHECK(msgs.contains(QStringLiteral("내보내는 중… 1 / 1통")));
  CHECK(msgs.contains(QStringLiteral("스냅샷 저장 중…")));
  db.close();

  // onBackupNow runs in a worker thread: UI stays live and list refreshes.
  QTemporaryDir wtmp;
  CHECK(wtmp.isValid());
  apppaths::setDataDirOverride(wtmp.path());
  const QString weml = wtmp.path() + "/eml";
  backupfix::writeFile(weml + "/first.eml", sample::emlImportant(now - 3000),
                       now);
  AppSettings ws;
  ws.sourceKind = QStringLiteral("eml");
  ws.emlFolder = weml;
  ws.backupDir = wtmp.path() + "/backup";
  CHECK(ws.save(apppaths::settingsPath()));
  MainWindow w(wtmp.path());
  w.show();
  CHECK(w.db()->countMails() == 1);
  backupfix::writeFile(weml + "/second.eml", sample::emlWaiting(now - 1000),
                       now);
  QMetaObject::invokeMethod(&w, "onBackupNow");
  CHECK(w.busy());  // returned at once; work continues off the UI thread
  QElapsedTimer wait;
  wait.start();
  while (w.busy() && wait.elapsed() < 10000) {
    app.processEvents();
    QThread::msleep(5);
  }
  CHECK(!w.busy());
  CHECK(w.db()->countMails() == 2);
  return finishTest("sol_outlook_tests");
}
