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

// Min HIGH (08:07): when db.begin() fails after a successful remote fetch,
// nothing is stored, the checkpoint stays put, the fetched UIDs are kept on
// the persisted retry list, and the next sync imports them once the DB is
// usable again.
int runSyncBeginFailChecks() {
  FakeImapServer::Folder inbox;
  inbox.name = QStringLiteral("INBOX");
  inbox.uidValidity = 777;
  inbox.messages.append({10, imaptest::rawMail(10)});
  inbox.messages.append({11, imaptest::rawMail(11)});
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
    // An already-open transaction makes BEGIN IMMEDIATE fail.
    CHECK(w.db()->begin());
    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(synctest::awaitStatus(w, QStringLiteral("동기화 실패")));
    CHECK(w.db()->countMails() == 0);
    CHECK(w.db()->meta(QStringLiteral("naver_last_sync_at")).isEmpty());
    const QStringList retry =
        imapRetryDecode(w.db()->meta(metaKey), 777);
    CHECK(retry.size() == 2);
    CHECK(retry.contains(QStringLiteral("10")));
    CHECK(retry.contains(QStringLiteral("11")));
    CHECK(w.db()->commit());
    CHECK(w.db()->countMails() == 0);

    // Failure clears: the next sync stores both mails and only then moves
    // the sync checkpoint.
    QMetaObject::invokeMethod(&w, "onNaverSync");
    CHECK(synctest::awaitStatus(w, QStringLiteral("동기화 완료")));
    CHECK(w.db()->countMails() == 2);
    CHECK(!w.db()->meta(QStringLiteral("naver_last_sync_at")).isEmpty());
    CHECK(imapRetryDecode(w.db()->meta(metaKey), 777).isEmpty());
    w.showDrawer(false);
    pump(30);
  }
  server.stop();
  return g_failures;
}
