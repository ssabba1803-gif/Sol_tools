#include <QStringList>
#include <QVector>

#include "Check.h"
#include "ImapTestUtil.h"
#include "core/ImapClient.h"

int runImapClientAppendChecks();

int runImapClientChecks() {
  using namespace imaptest;
  FakeImapServer server({inboxFolder()});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(server.start(&err));
  ImapClient c(loopCfg(server.port()));
  CHECK(c.connectToServer(&err));
  CHECK(c.login(&err));
  QVector<ImapFolder> folders;
  CHECK(c.list(&folders, &err));
  CHECK(folders.size() == 1 &&
        folders.at(0).rawName == QStringLiteral("INBOX"));
  qint64 uidv = 0;
  CHECK(c.examine(QStringLiteral("INBOX"), &uidv, &err));
  CHECK(uidv == 777);
  QVector<quint32> uids;
  CHECK(c.uidSearchAll(&uids, &err));
  CHECK(uids.size() == 2 && uids.contains(10) && uids.contains(11));
  QByteArray raw;
  CHECK(c.uidFetch(11, &raw, &err));
  CHECK(raw == rawMail(11));
  QVector<quint32> newer;
  CHECK(c.uidSearchSince(10, &newer, &err));
  CHECK(newer.size() == 1 && newer.first() == 11);
  CHECK(!c.appendMessage(QStringLiteral("INBOX"),
                         QByteArray("Subject: x\r\n\r\ny\r\n"), &err));
  CHECK(err.contains(QStringLiteral("읽기 전용")));
  c.logout();
  const QStringList cmds = server.commands();
  CHECK(anyVerb(cmds, "EXAMINE"));
  CHECK(anyHas(cmds, "BODY.PEEK[]"));
  CHECK(!anyVerb(cmds, "SELECT"));
  CHECK(!anyVerb(cmds, "STORE"));
  CHECK(!anyVerb(cmds, "EXPUNGE"));
  CHECK(!anyVerb(cmds, "DELETE"));
  CHECK(!anyVerb(cmds, "UID", "STORE"));

  // Wrong password: Korean hint, password never echoed back.
  ImapClient bad(loopCfg(server.port(), QStringLiteral("id@naver.com"),
                         QStringLiteral("wrong-pw-123")));
  CHECK(bad.connectToServer(&err));
  CHECK(!bad.login(&err));
  CHECK(err.contains(QStringLiteral("앱 비밀번호")));
  CHECK(err.contains(QStringLiteral("IMAP")));
  CHECK(!err.contains(QStringLiteral("wrong-pw-123")));
  bad.logout();

  // Injection is rejected before any connection is made.
  ImapConfig inj = loopCfg(server.port());
  inj.account = QStringLiteral("id\r\nLOGOUT");
  ImapClient injClient(inj);
  CHECK(!injClient.connectToServer(&err));
  CHECK(err.contains(QStringLiteral("줄바꿈")));
  server.stop();
  runImapClientAppendChecks();
  return g_failures;
}
