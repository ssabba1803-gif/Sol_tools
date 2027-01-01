#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMetaObject>
#include <QTemporaryDir>

#include "Check.h"
#include "FakeImapServer.h"
#include "ImapTestUtil.h"
#include "core/AppPaths.h"
#include "core/MailDatabase.h"
#include "core/SecretStore.h"
#include "ui/MainWindow.h"
#include "ui/NaverImapPanel.h"
#include "ui/SettingsDrawer.h"
#include "ui/Theme.h"

int runNaverCheckpointChecks();
int runSyncLocalFailChecks();
int runSyncBeginFailChecks();
int runSyncCommitFailChecks();

namespace {

bool waitStatus(MainWindow& w, const QString& needle) {
  return waitUntil(
      [&w, needle]() {
        return w.statusBadge()->text().contains(needle);
      },
      4000);
}

}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  app.setStyleSheet(theme::appStyle());
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  qputenv("SOL_MAIL_IMAP_TEST_PLAIN", "1");
  const QString backupDir = tmp.filePath(QStringLiteral("backup"));
  const QString mailDir =
      QDir(backupDir).filePath(QStringLiteral("mail/2027/01"));
  CHECK(QDir().mkpath(mailDir));
  QFile eml(QDir(mailDir).filePath(QStringLiteral("one.eml")));
  CHECK(eml.open(QIODevice::WriteOnly));
  eml.write("Subject: restore me\nMessage-ID: <restore-1@test>\n\nhi\n");
  eml.close();

  FakeImapServer server({imaptest::inboxFolder()});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(server.start(&err));
  {
    MainWindow w(tmp.path());
    w.show();
    pump(120);
    w.showDrawer(true);
    pump(60);
    AppSettings nv;
    nv.sourceKind = QStringLiteral("naver_imap");
    nv.naverImapHost = QStringLiteral("127.0.0.1");
    nv.naverImapPort = server.port();
    nv.naverImapAccount = QStringLiteral("id@naver.com");
    nv.naverImapPassword = QStringLiteral("app-pass");
    nv.naverImapRecent = 1;
    nv.backupDir = backupDir;
    nv.syncInbox = true;
    nv.syncSent = false;
    nv.syncDeleted = false;
    w.drawer()->load(nv);
    pump(50);

    // 동기화 button path: recent 1 mail is imported into the local DB.
    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(waitStatus(w, QStringLiteral("동기화 완료")));
    CHECK(w.db()->countMails() == 1);
    CHECK(w.statusBadge()->text().contains(QStringLiteral("네이버 IMAP")));
    CHECK(w.drawer()->accountStatusLabel()->text().contains(
        QStringLiteral("동기화 완료")));

    // Restore asks for confirmation first; cancel changes nothing.
    bool asked = false;
    QString seen;
    w.setConfirmHook([&](const QString&, const QString& text) {
      asked = true;
      seen = text;
      return false;
    });
    QMetaObject::invokeMethod(&w, "onNaverRestore");
    pump(120);
    CHECK(asked);
    CHECK(server.appended().isEmpty());

    // Accept: one mail is APPENDed to INBOX.
    w.setConfirmHook([&](const QString&, const QString& text) {
      asked = true;
      seen = text;
      return true;
    });
    QMetaObject::invokeMethod(&w, "onNaverRestore");
    CHECK(waitStatus(w, QStringLiteral("업로드 1통")));
    CHECK(seen.contains(QStringLiteral("id@naver.com")));
    CHECK(seen.contains(QStringLiteral("INBOX")));
    CHECK(seen.contains(QStringLiteral("1통")));
    CHECK(seen.contains(QStringLiteral("삭제·수정하지 않습니다")));
    CHECK(server.appended().size() == 1);
    CHECK(w.drawer()->accountStatusLabel()->text().contains(
        QStringLiteral("업로드 1통")));
    CHECK(!w.busy());

    // Running the same backup again skips the restored mail.
    QMetaObject::invokeMethod(&w, "onNaverRestore");
    CHECK(waitStatus(w, QStringLiteral("건너뜀 1통")));
    CHECK(server.appended().size() == 1);

    // 연결 해제 removes the stored app password.
    SecretStore* store = sharedSecretStore();
    CHECK(store != nullptr);
    if (store) {
      const QString key =
          imapPasswordKey(nv.naverImapHost, nv.naverImapAccount);
      CHECK(store->store(key, QStringLiteral("app-pass"), &err));
      QMetaObject::invokeMethod(&w, "onNaverDisconnect");
      CHECK(store->load(key, nullptr).isEmpty());
    }
    CHECK(w.drawer()->naverPanel()->passwordEdit()->text().isEmpty());
    CHECK(w.statusBadge()->text().contains(QStringLiteral("연결 해제")));
    w.showDrawer(false);
    pump(30);
  }
  server.stop();
  runNaverCheckpointChecks();
  runSyncLocalFailChecks();
  runSyncBeginFailChecks();
  runSyncCommitFailChecks();
  apppaths::setDataDirOverride(QString());
  qunsetenv("SOL_MAIL_IMAP_TEST_PLAIN");
  return finishTest("sol_naver_window_tests");
}
