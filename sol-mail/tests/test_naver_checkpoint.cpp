#include <QLabel>
#include <QMetaObject>
#include <QTemporaryDir>

#include "Check.h"
#include "FakeImapServer.h"
#include "ImapTestUtil.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/MailDatabase.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

namespace {

bool awaitStatus(MainWindow& w, const QString& needle) {
  return waitUntil(
      [&w, needle]() {
        return w.statusBadge()->text().contains(needle);
      },
      5000);
}

int countCmd(const QStringList& cmds, const QString& needle) {
  int n = 0;
  for (const QString& line : cmds) {
    if (line.contains(needle)) {
      ++n;
    }
  }
  return n;
}

}  // namespace

// Min HIGH: a partial IMAP sync (some mails imported, one UID failed) must
// not advance naver_last_sync_at, and the next sync requests the missed UID
// again and advances the checkpoint only after the run is complete.
int runNaverCheckpointChecks() {
  FakeImapServer::Folder inbox;
  inbox.name = QStringLiteral("INBOX");
  inbox.uidValidity = 777;
  inbox.messages.append({10, imaptest::rawMail(10)});
  inbox.messages.append({11, imaptest::rawMail(11)});
  inbox.messages.append({12, imaptest::rawMail(12)});
  FakeImapServer server({inbox});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  server.setFailFetchUid(11);
  QString err;
  CHECK(server.start(&err));
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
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
    nv.naverImapRecent = 5;
    nv.syncInbox = true;
    nv.syncSent = false;
    nv.syncDeleted = false;
    w.drawer()->load(nv);
    pump(50);

    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(awaitStatus(w, QStringLiteral("일부 동기화")));
    CHECK(w.db()->countMails() == 2);
    CHECK(w.db()->meta(QStringLiteral("naver_last_sync_at")).isEmpty());

    // Failure clears: the retry fetches the missed UID 11 and only then
    // advances the sync checkpoint.
    server.setFailFetchUid(0);
    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(awaitStatus(w, QStringLiteral("동기화 완료")));
    CHECK(w.db()->countMails() == 3);
    CHECK(!w.db()->meta(QStringLiteral("naver_last_sync_at")).isEmpty());
    CHECK(countCmd(server.commands(), QStringLiteral("UID FETCH 11")) == 2);
    w.showDrawer(false);
    pump(30);
  }
  server.stop();
  return g_failures;
}
