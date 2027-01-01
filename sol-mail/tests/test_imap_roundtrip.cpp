#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStringList>
#include <QTemporaryDir>

#include "Check.h"
#include "FakeImapServer.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/BackupService.h"
#include "core/EmlParser.h"
#include "core/ImapRestore.h"
#include "core/ImapRestoreUtil.h"

namespace {

QByteArray rawMail(int n) {
  const QByteArray ns = QByteArray::number(n);
  return "From: sender" + ns + " <s" + ns +
         "@naver.com>\r\nTo: id@naver.com\r\nSubject: backup mail " + ns +
         "\r\nDate: Mon, 01 Jan 2027 10:00:00 +0900\r\nMessage-ID: <m" + ns +
         "@test>\r\nContent-Type: text/plain; charset=utf-8\r\n\r\nbody " +
         ns + "\r\n";
}

FakeImapServer::Folder inboxWithTwo() {
  FakeImapServer::Folder f;
  f.name = QStringLiteral("INBOX");
  f.uidValidity = 555;
  f.messages.append({10, rawMail(10)});
  f.messages.append({11, rawMail(11)});
  return f;
}

AppSettings loopSettings(quint16 port, const QString& backupDir) {
  AppSettings s;
  s.sourceKind = QStringLiteral("naver_imap");
  s.naverImapHost = QStringLiteral("127.0.0.1");
  s.naverImapPort = port;
  s.naverImapAccount = QStringLiteral("id@naver.com");
  s.naverImapPassword = QStringLiteral("app-pass");
  s.naverImapRecent = 100;
  s.backupDir = backupDir;
  s.syncInbox = true;
  s.syncSent = false;
  s.syncDeleted = false;
  s.syncFolders.clear();
  return s;
}

}  // namespace

int runImapRoundTripChecks() {
  QTemporaryDir data;
  CHECK(data.isValid());
  apppaths::setDataDirOverride(data.path());
  qputenv("SOL_MAIL_IMAP_TEST_PLAIN", "1");
  FakeImapServer source({inboxWithTwo()});
  source.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(source.start(&err));

  const QString backupDir = data.filePath(QStringLiteral("backup"));
  const AppSettings s = loopSettings(source.port(), backupDir);
  MailDatabase db;
  CHECK(db.open(apppaths::dbPath(), &err));
  BackupService svc(db, s, apppaths::dataDir());
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const BackupReport rep = svc.runBackupNow(now);
  CHECK(rep.ok);
  CHECK(rep.fetched == 2);
  CHECK(rep.imported == 2);
  CHECK(rep.exportedMails == 2);
  CHECK(rep.duplicates == 0);
  const QString mailDir = QDir(backupDir).filePath(QStringLiteral("mail"));
  const QStringList emls = imapCollectEmlFiles(mailDir);
  CHECK(emls.size() == 2);
  CHECK(QFile::exists(
      QDir(backupDir).filePath(QStringLiteral("db/sol-mail-snapshot.sqlite"))));
  db.close();
  source.stop();

  // Restore the local .eml backup into a fresh Naver INBOX.
  FakeImapServer target({FakeImapServer::Folder{
      QStringLiteral("INBOX"), 900, {}}});
  target.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  CHECK(target.start(&err));
  ImapConfig cfg;
  cfg.host = QStringLiteral("127.0.0.1");
  cfg.port = target.port();
  cfg.account = QStringLiteral("id@naver.com");
  cfg.password = QStringLiteral("app-pass");
  cfg.timeoutMs = 1500;
  cfg.allowPlainLoopback = true;
  const QString journal =
      QDir(apppaths::dataDir())
          .filePath(QStringLiteral("naver_restore_journal.json"));
  ImapRestoreService restore(cfg, journal);
  const ImapRestoreReport r = restore.restoreFiles(emls);
  CHECK(r.ok());
  CHECK(r.uploaded == 2 && r.skipped == 0 && r.failed == 0);
  const QVector<QByteArray> uploaded = target.appended();
  CHECK(uploaded.size() == 2);
  QStringList subjects;
  for (const QByteArray& raw : uploaded) {
    const RawMail m = eml::Parser::parse(raw, QStringLiteral("x"));
    subjects.append(m.subject);
    CHECK(m.bodyText.contains(QStringLiteral("body 1")));
  }
  subjects.sort();
  CHECK(subjects.size() == 2);
  CHECK(subjects.at(0) == QStringLiteral("backup mail 10"));
  CHECK(subjects.at(1) == QStringLiteral("backup mail 11"));
  // Re-running the same backup restore skips (Message-ID journal).
  ImapRestoreReport again = restore.restoreFiles(emls);
  CHECK(again.ok());
  CHECK(again.uploaded == 0 && again.skipped == 2);
  CHECK(target.appended().size() == 2);
  target.stop();

  apppaths::setDataDirOverride(QString());
  qunsetenv("SOL_MAIL_IMAP_TEST_PLAIN");
  return g_failures;
}
