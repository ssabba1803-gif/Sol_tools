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

// Min HIGH (08:07): when db.commit() fails after a successful remote fetch,
// the batch is rolled back, the checkpoint stays put, and every fetched UID
// stays on the persisted retry list for the next sync.
int runSyncCommitFailChecks() {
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
    synctest::loadNaver(w, server, 5);
    const QString metaKey = synctest::inboxRetryKey();
    // A deferred foreign key violation fails COMMIT (not the INSERT).
    CHECK(w.db()->exec(QStringLiteral("PRAGMA foreign_keys=ON;")));
    CHECK(w.db()->exec(QStringLiteral(
        "CREATE TABLE commit_guard(id INTEGER REFERENCES mails(id) "
        "DEFERRABLE INITIALLY DEFERRED);")));
    CHECK(w.db()->exec(QStringLiteral(
        "CREATE TRIGGER guard_commit AFTER INSERT ON mails "
        "BEGIN INSERT INTO commit_guard(id) VALUES(-new.id); END;")));
    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(synctest::awaitStatus(w, QStringLiteral("동기화 실패")));
    CHECK(w.db()->countMails() == 0);
    CHECK(w.db()->meta(QStringLiteral("naver_last_sync_at")).isEmpty());
    const QStringList retry =
        imapRetryDecode(w.db()->meta(metaKey), 777);
    CHECK(retry.size() == 3);
    CHECK(retry.contains(QStringLiteral("10")));
    CHECK(retry.contains(QStringLiteral("11")));
    CHECK(retry.contains(QStringLiteral("12")));
    CHECK(w.db()->exec(QStringLiteral("DROP TRIGGER guard_commit;")));
    CHECK(w.db()->exec(QStringLiteral("DROP TABLE commit_guard;")));
    CHECK(w.db()->exec(QStringLiteral("PRAGMA foreign_keys=OFF;")));

    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(synctest::awaitStatus(w, QStringLiteral("동기화 완료")));
    CHECK(w.db()->countMails() == 3);
    CHECK(!w.db()->meta(QStringLiteral("naver_last_sync_at")).isEmpty());
    CHECK(imapRetryDecode(w.db()->meta(metaKey), 777).isEmpty());
    CHECK(synctest::countCmd(server.commands(),
                             QStringLiteral("UID FETCH 10")) == 2);
    w.showDrawer(false);
    pump(30);
  }
  server.stop();
  return g_failures;
}
