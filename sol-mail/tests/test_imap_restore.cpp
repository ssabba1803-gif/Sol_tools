#include "Check.h"
#include "FakeImapServer.h"
#include "ImapRestoreTestUtil.h"
#include "core/ImapRestore.h"
#include "core/ImapRestoreUtil.h"

int runImapRestoreCleanChecks();

namespace {

void partialFailureAndSkipCases() {
  using namespace restoretest;
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QStringList files = makeBackupFiles(tmp);
  const QString journal = tmp.filePath(QStringLiteral("journal.json"));
  FakeImapServer server(
      {FakeImapServer::Folder{QStringLiteral("INBOX"), 5, {}}});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  server.setFailAppendToken("POISON");
  QString err;
  CHECK(server.start(&err));
  ImapRestoreService svc(cfgFor(server.port()), journal);
  ImapRestoreReport r = svc.restoreFiles(files);
  CHECK(r.error.isEmpty());
  CHECK(r.uploaded == 2);
  CHECK(r.skipped == 0);
  CHECK(r.failed == 1);
  CHECK(r.failures.size() == 1 &&
        r.failures.first().contains(QStringLiteral("poison.eml")));
  CHECK(r.summary() ==
        QStringLiteral("업로드 2통 · 건너뜀 0통 · 실패 1통"));
  const QVector<QByteArray> up = server.appended();
  CHECK(up.size() == 2);
  if (up.size() == 2) {
    const QByteArray expectA = imapNormalizeCrlf(
        "Subject: A\r\nMessage-ID: <a@test>\r\n\r\nbody a\r\n");
    CHECK(up.at(0) == expectA);
    CHECK(!hasLoneLf(up.at(0)));
    CHECK(!hasLoneLf(up.at(1)));
  }
  // Same backup again: uploaded mails are skipped by the journal, the poison
  // mail is retried and fails again, others keep going.
  ImapRestoreReport r2 = svc.restoreFiles(files);
  CHECK(r2.uploaded == 0);
  CHECK(r2.skipped == 2);
  CHECK(r2.failed == 1);
  CHECK(server.appended().size() == 2);
  const QStringList cmds = server.commands();
  bool sawAppend = false;
  for (const QString& line : cmds) {
    CHECK(!line.contains(QStringLiteral(" STORE ")));
    CHECK(!line.contains(QStringLiteral(" EXPUNGE")));
    CHECK(!line.contains(QStringLiteral(" DELETE ")));
    CHECK(!line.contains(QStringLiteral(" SELECT ")));
    if (line.contains(QStringLiteral(" APPEND \"INBOX\" {"))) {
      sawAppend = true;
    }
  }
  CHECK(sawAppend);
  server.stop();
}

}  // namespace

int runImapRestoreChecks() {
  partialFailureAndSkipCases();
  runImapRestoreCleanChecks();
  return g_failures;
}
