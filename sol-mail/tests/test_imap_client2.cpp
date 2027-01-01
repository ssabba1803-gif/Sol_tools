#include <QStringList>
#include <QVector>

#include "Check.h"
#include "ImapTestUtil.h"
#include "core/ImapClient.h"

int runImapClientAppendChecks() {
  using namespace imaptest;
  QString err;
  // Append-capable client (restore path) sends APPEND with a literal.
  FakeImapServer srv2({inboxFolder()});
  srv2.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  CHECK(srv2.start(&err));
  ImapClient app(loopCfg(srv2.port()), true);
  CHECK(app.connectToServer(&err));
  CHECK(app.login(&err));
  const QByteArray payload = "Subject: restored\r\n\r\nbody\r\n";
  CHECK(app.appendMessage(QStringLiteral("INBOX"), payload, &err));
  app.logout();
  const QVector<QByteArray> uploaded = srv2.appended();
  CHECK(uploaded.size() == 1 && uploaded.first() == payload);
  const QStringList cmds2 = srv2.commands();
  CHECK(anyVerb(cmds2, "APPEND"));
  CHECK(hasAppendLength(cmds2, payload.size()));
  const QString expectHead =
      QStringLiteral("A002 APPEND \"INBOX\" {%1}").arg(payload.size());
  bool exactHead = false;
  for (const QString& line : cmds2) {
    if (line == expectHead) {
      exactHead = true;
    }
  }
  CHECK(exactHead);
  CHECK(!anyHas(cmds2, "{0}"));
  CHECK(!anyVerb(cmds2, "STORE"));
  CHECK(!anyVerb(cmds2, "EXPUNGE"));
  CHECK(!anyVerb(cmds2, "DELETE"));
  srv2.stop();

  // The server echoing the password back must still never leak it into the
  // error message.
  FakeImapServer echo({inboxFolder()});
  echo.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  echo.setFailLogin(true, true);
  CHECK(echo.start(&err));
  ImapClient echoClient(
      loopCfg(echo.port(), QStringLiteral("id@naver.com"),
              QStringLiteral("secret-XYZ")));
  CHECK(echoClient.connectToServer(&err));
  CHECK(!echoClient.login(&err));
  CHECK(err.contains(QStringLiteral("AUTHENTICATIONFAILED")));
  CHECK(!err.contains(QStringLiteral("secret-XYZ")));
  echoClient.logout();
  echo.stop();

  // Default transport stays TLS with verification; plaintext is only used
  // for loopback when the test seam is enabled.
  FakeImapServer srv3({inboxFolder()});
  CHECK(srv3.start(&err));
  ImapConfig tls = loopCfg(srv3.port());
  tls.allowPlainLoopback = false;
  tls.timeoutMs = 700;
  ImapClient tlsClient(tls);
  CHECK(!tlsClient.connectToServer(&err));
  CHECK(err.contains(QStringLiteral("TLS")));
  CHECK(srv3.commands().isEmpty());
  ImapConfig remote = loopCfg(srv3.port());
  remote.host = QStringLiteral("imap.naver.com");
  remote.allowPlainLoopback = true;
  ImapClient remoteClient(remote);
  CHECK(!remoteClient.connectToServer(&err));
  CHECK(err.contains(QStringLiteral("TLS")));
  srv3.stop();

  // 자체 M3: an untagged line arriving before the "+" continuation must not
  // make APPEND miss the continuation (payload still uploaded once).
  FakeImapServer srv4({inboxFolder()});
  srv4.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  srv4.setUntaggedBeforeContinuation(true);
  CHECK(srv4.start(&err));
  ImapClient untag(loopCfg(srv4.port()), true);
  CHECK(untag.connectToServer(&err));
  CHECK(untag.login(&err));
  const QByteArray payload4 = "Subject: untagged\r\n\r\nbody4\r\n";
  CHECK(untag.appendMessage(QStringLiteral("INBOX"), payload4, &err));
  untag.logout();
  const QVector<QByteArray> up4 = srv4.appended();
  CHECK(up4.size() == 1 && up4.first() == payload4);
  srv4.stop();
  return g_failures;
}
