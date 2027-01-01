#include "Check.h"
#include "FakeImapServer.h"
#include "ImapRestoreTestUtil.h"
#include "core/ImapRestore.h"

namespace {

void cleanRoundTripCases() {
  using namespace restoretest;
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QStringList files = makeBackupFiles(tmp);
  const QString journal = tmp.filePath(QStringLiteral("journal.json"));
  FakeImapServer server(
      {FakeImapServer::Folder{QStringLiteral("INBOX"), 9, {}}});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(server.start(&err));
  const QStringList good{files.at(0), files.at(1)};
  ImapRestoreService svc(cfgFor(server.port()), journal);
  ImapRestoreReport r = svc.restoreFiles(good);
  CHECK(r.ok());
  CHECK(r.uploaded == 2 && r.skipped == 0 && r.failed == 0);
  // New service instance reads the saved journal and skips both.
  ImapRestoreService svc2(cfgFor(server.port()), journal);
  ImapRestoreReport r2 = svc2.restoreFiles(good);
  CHECK(r2.ok());
  CHECK(r2.uploaded == 0 && r2.skipped == 2);
  CHECK(server.appended().size() == 2);
  server.stop();

  // Fatal auth error stops the run with the Naver guidance.
  FakeImapServer locked(
      {FakeImapServer::Folder{QStringLiteral("INBOX"), 1, {}}});
  locked.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("other"));
  CHECK(locked.start(&err));
  const QString journal2 = journal + QStringLiteral(".2");
  ImapRestoreService svc3(cfgFor(locked.port()), journal2);
  ImapRestoreReport r3 = svc3.restoreFiles(QStringList{files.at(0)});
  CHECK(!r3.error.isEmpty());
  CHECK(r3.error.contains(QStringLiteral("앱 비밀번호")));
  CHECK(r3.uploaded == 0);
  locked.stop();

  // Corrupt journal fails closed instead of re-uploading.
  const QString badJournal = tmp.filePath(QStringLiteral("bad.json"));
  writeFile(badJournal, "{broken");
  ImapRestoreService svc4(cfgFor(1), badJournal);
  ImapRestoreReport r4 = svc4.restoreFiles(QStringList{files.at(0)});
  CHECK(r4.error.contains(QStringLiteral("저널")));
  CHECK(r4.uploaded == 0);
}

}  // namespace

int runImapRestoreCleanChecks() {
  cleanRoundTripCases();
  return g_failures;
}
