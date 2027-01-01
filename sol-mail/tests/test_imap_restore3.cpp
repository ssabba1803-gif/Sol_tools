#include <QStringList>
#include <QTemporaryDir>

#include "Check.h"
#include "FakeImapServer.h"
#include "ImapRestoreTestUtil.h"
#include "core/ImapRestore.h"

namespace {

FakeImapServer::Folder inboxWith(const QByteArray& raw) {
  FakeImapServer::Folder f;
  f.name = QStringLiteral("INBOX");
  f.uidValidity = 9;
  if (!raw.isEmpty()) {
    f.messages.append({1, raw});
  }
  return f;
}

bool anyHas(const QStringList& cmds, const QByteArray& needle) {
  for (const QString& line : cmds) {
    if (line.toUtf8().contains(needle)) {
      return true;
    }
  }
  return false;
}

// Min/자체 H2-a: restoring into the original account with a fresh journal
// must not duplicate a mail whose Message-ID is already in server INBOX.
void alreadyOnServerCase() {
  using namespace restoretest;
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QByteArray orig =
      "Subject: 원본\r\nMessage-ID: <orig@test>\r\n\r\nbody orig\r\n";
  FakeImapServer server({inboxWith(orig)});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(server.start(&err));
  const QString eml = tmp.filePath(QStringLiteral("orig.eml"));
  CHECK(restoretest::writeFile(
      eml, "Subject: 원본\nMessage-ID: <orig@test>\n\nbody orig\n"));
  const QString journal = tmp.filePath(QStringLiteral("j.json"));
  ImapRestoreService svc(cfgFor(server.port()), journal);
  ImapRestoreReport r = svc.restoreFiles(QStringList{eml});
  CHECK(r.ok());
  CHECK(r.uploaded == 0 && r.skipped == 1 && r.failed == 0);
  CHECK(server.appended().isEmpty());
  CHECK(anyHas(server.commands(), "UID SEARCH HEADER Message-ID"));
  CHECK(!anyHas(server.commands(), " SELECT "));
  CHECK(!anyHas(server.commands(), "STORE "));
  // The skip was written to the journal: the next run skips immediately.
  ImapRestoreReport r2 = svc.restoreFiles(QStringList{eml});
  CHECK(r2.ok() && r2.skipped == 1 && r2.uploaded == 0);
  CHECK(server.appended().isEmpty());
  server.stop();
}

// Min/자체 H2-b: APPEND succeeds but the journal save fails; the retry must
// find the mail on the server (Message-ID search) and skip instead of
// uploading the same Message-ID twice.
void journalSaveFailureRetryCase() {
  using namespace restoretest;
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString eml = tmp.filePath(QStringLiteral("c.eml"));
  CHECK(writeFile(eml, "Subject: C\nMessage-ID: <c@test>\n\nbody c\n"));
  FakeImapServer server({inboxWith(QByteArray())});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(server.start(&err));
  // A regular file where the journal folder should be: loading sees no
  // journal, but saving fails after APPEND has already succeeded.
  const QString blocker = tmp.filePath(QStringLiteral("blocker"));
  CHECK(writeFile(blocker, "x"));
  const QString badJournal = blocker + QStringLiteral("/journal.json");
  ImapRestoreService svc1(cfgFor(server.port()), badJournal);
  ImapRestoreReport r1 = svc1.restoreFiles(QStringList{eml});
  CHECK(r1.uploaded == 1);
  CHECK(!r1.error.isEmpty());
  CHECK(!r1.ok());
  CHECK(server.appended().size() == 1);

  const QString journal = tmp.filePath(QStringLiteral("ok.json"));
  ImapRestoreService svc2(cfgFor(server.port()), journal);
  ImapRestoreReport r2 = svc2.restoreFiles(QStringList{eml});
  CHECK(r2.ok());
  CHECK(r2.uploaded == 0 && r2.skipped == 1 && r2.failed == 0);
  CHECK(server.appended().size() == 1);
  // Journal now has the key, so a third run skips without uploading.
  ImapRestoreReport r3 = svc2.restoreFiles(QStringList{eml});
  CHECK(r3.ok() && r3.uploaded == 0 && r3.skipped == 1);
  CHECK(server.appended().size() == 1);
  server.stop();
}

}  // namespace

int runImapRestoreDupChecks() {
  alreadyOnServerCase();
  journalSaveFailureRetryCase();
  return g_failures;
}
