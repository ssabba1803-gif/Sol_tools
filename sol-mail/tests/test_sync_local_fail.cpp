#include <QMetaObject>
#include <QTemporaryDir>

#include "Check.h"
#include "FakeImapServer.h"
#include "ImapTestUtil.h"
#include "SyncTestUtil.h"
#include "core/AppPaths.h"
#include "core/ImapSource.h"
#include "core/MailDatabase.h"
#include "ui/MainWindow.h"

// Min HIGH (08:07): a remote FETCH that succeeds is not enough to advance the
// sync checkpoint. When one fetched mail fails to store locally, the run is
// incomplete, the checkpoint stays put, and that UID goes back on the
// persisted retry list so the next sync re-fetches it even after it slides
// out of the recent window.
int runSyncLocalFailChecks() {
  FakeImapServer::Folder inbox;
  inbox.name = QStringLiteral("INBOX");
  inbox.uidValidity = 777;
  inbox.messages.append({10, imaptest::rawMail(10)});
  inbox.messages.append({11, imaptest::rawMail(11)});
  inbox.messages.append({12, imaptest::rawMail(12)});
  FakeImapServer server({inbox});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(server.start(&err));
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  {
    MainWindow w(tmp.path());
    synctest::loadNaver(w, server, 3);
    // Local insert fails for UID 11 only (one mail = one SAVEPOINT).
    CHECK(w.db()->exec(QStringLiteral(
        "CREATE TRIGGER block_11 BEFORE INSERT ON mails "
        "WHEN new.source_key LIKE '%:11' "
        "BEGIN SELECT RAISE(ABORT, 'local-fail'); END;")));
    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(synctest::awaitStatus(w, QStringLiteral("일부 동기화")));
    CHECK(w.db()->countMails() == 2);
    CHECK(w.db()->meta(QStringLiteral("naver_last_sync_at")).isEmpty());
    const QString metaKey = synctest::inboxRetryKey();
    CHECK(imapRetryDecode(w.db()->meta(metaKey), 777) ==
          QStringList{QStringLiteral("11")});
    CHECK(w.db()->exec(QStringLiteral("DROP TRIGGER block_11;")));

    // New mails push UID 11 out of recent=3; the retry list still brings it
    // back, and only the complete run advances the checkpoint.
    server.addMessage(QStringLiteral("INBOX"), 13, imaptest::rawMail(13));
    server.addMessage(QStringLiteral("INBOX"), 14, imaptest::rawMail(14));
    server.addMessage(QStringLiteral("INBOX"), 15, imaptest::rawMail(15));
    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(synctest::awaitStatus(w, QStringLiteral("동기화 완료")));
    CHECK(w.db()->countMails() == 6);
    CHECK(!w.db()->meta(QStringLiteral("naver_last_sync_at")).isEmpty());
    CHECK(imapRetryDecode(w.db()->meta(metaKey), 777).isEmpty());
    CHECK(synctest::countCmd(server.commands(),
                             QStringLiteral("UID FETCH 11")) == 2);
    w.showDrawer(false);
    pump(30);
  }
  server.stop();
  return g_failures;
}
