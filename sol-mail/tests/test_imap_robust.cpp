#include <QSet>
#include <QStringList>
#include <QVector>

#include "Check.h"
#include "FakeImapServer.h"
#include "core/ImapSource.h"

namespace {

QByteArray mailN(int n) {
  const QByteArray ns = QByteArray::number(n);
  return "From: s" + ns + " <s" + ns + "@naver.com>\r\nTo: id@naver.com\r\n"
         "Subject: mail " + ns + "\r\nMessage-ID: <m" + ns + "@test>\r\n"
         "Content-Type: text/plain; charset=utf-8\r\n\r\nbody " + ns + "\r\n";
}

ImapConfig robustCfg(quint16 port) {
  ImapConfig c;
  c.host = QStringLiteral("127.0.0.1");
  c.port = port;
  c.account = QStringLiteral("id@naver.com");
  c.password = QStringLiteral("app-pass");
  c.recentCount = 100;
  c.timeoutMs = 1500;
  c.allowPlainLoopback = true;
  return c;
}

int countCommand(const QStringList& cmds, const QString& needle) {
  int n = 0;
  for (const QString& line : cmds) {
    if (line.contains(needle)) {
      ++n;
    }
  }
  return n;
}

}  // namespace

// Min/자체 H1: a transient FETCH failure on a middle UID must be reported
// (never silently successful) and that UID must be retried on the next sync.
int runImapRetryChecks() {
  FakeImapServer::Folder inbox;
  inbox.name = QStringLiteral("INBOX");
  inbox.uidValidity = 777;
  inbox.messages.append({10, mailN(10)});
  inbox.messages.append({11, mailN(11)});
  inbox.messages.append({12, mailN(12)});
  FakeImapServer server({inbox});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  server.setFailFetchUid(11);
  QString err;
  CHECK(server.start(&err));
  ImapSource src(robustCfg(server.port()));
  QSet<QString> seen;
  src.setSeenFilter([&seen](const QString& key) { return seen.contains(key); });
  FolderPolicy p;
  p.inbox = true;
  p.sent = false;
  p.deleted = false;

  FetchResult r1 = src.fetchSince(0, p);
  CHECK(!r1.ok());
  CHECK(r1.failed == 1);
  CHECK(r1.error.contains(QStringLiteral("UID 11")));
  CHECK(r1.mails.size() == 2);
  if (r1.mails.size() != 2) {
    server.stop();
    return g_failures;
  }
  CHECK(r1.mails.at(0).sourceKey.endsWith(QStringLiteral(":777:10")));
  CHECK(r1.mails.at(1).sourceKey.endsWith(QStringLiteral(":777:12")));
  for (const RawMail& m : r1.mails) {
    seen.insert(m.sourceKey);
  }

  // 2nd sync: UID 11 is inside the seen window but still unseen -> retried.
  server.setFailFetchUid(0);
  FetchResult r2 = src.fetchSince(0, p);
  CHECK(r2.ok());
  CHECK(r2.failed == 0);
  CHECK(r2.mails.size() == 1);
  if (r2.mails.size() == 1) {
    CHECK(r2.mails.at(0).sourceKey.endsWith(QStringLiteral(":777:11")));
    CHECK(r2.mails.at(0).bodyText.contains(QStringLiteral("body 11")));
    seen.insert(r2.mails.at(0).sourceKey);
  }
  FetchResult r3 = src.fetchSince(0, p);
  CHECK(r3.ok() && r3.mails.isEmpty());
  CHECK(countCommand(server.commands(), QStringLiteral("UID FETCH 11")) == 2);
  server.stop();
  return g_failures;
}

// 자체 M1/M2: SPECIAL-USE flags pick the canonical folder, \Noselect is
// skipped, and one folder's EXAMINE failure is reported while the mails
// already fetched from the other folders are kept.
int runImapFolderChecks() {
  FakeImapServer::Folder inbox;
  inbox.name = QStringLiteral("INBOX");
  inbox.uidValidity = 500;
  inbox.messages.append({1, mailN(1)});
  FakeImapServer::Folder sent;
  sent.name = QStringLiteral("기타보관함");
  sent.uidValidity = 501;
  sent.flags = QStringLiteral("\\HasNoChildren \\Sent");
  sent.messages.append({2, mailN(2)});
  FakeImapServer::Folder noselect;
  noselect.name = QStringLiteral("Hybrid");
  noselect.flags = QStringLiteral("\\Noselect \\HasChildren");
  FakeImapServer::Folder broken;
  broken.name = QStringLiteral("Broken");
  broken.uidValidity = 502;
  broken.examineFails = true;
  FakeImapServer server({inbox, sent, noselect, broken});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(server.start(&err));
  ImapSource src(robustCfg(server.port()));
  FolderPolicy p;
  p.inbox = true;
  p.sent = true;
  p.deleted = false;
  p.extra = QStringList{QStringLiteral("*")};

  FetchResult r = src.fetchSince(0, p);
  CHECK(!r.ok());
  CHECK(r.error.contains(QStringLiteral("Broken")));
  CHECK(r.mails.size() == 2);
  if (r.mails.size() == 2) {
    CHECK(r.mails.at(0).folder == QStringLiteral("INBOX"));
    CHECK(r.mails.at(0).sourceKey.endsWith(QStringLiteral(":500:1")));
    CHECK(r.mails.at(1).folder == QStringLiteral("Sent"));
    CHECK(r.mails.at(1).sourceKey.endsWith(QStringLiteral(":501:2")));
  }
  const QStringList cmds = server.commands();
  CHECK(countCommand(cmds, QStringLiteral("EXAMINE \"Hybrid\"")) == 0);
  CHECK(countCommand(cmds, QStringLiteral("EXAMINE \"Broken\"")) == 1);
  CHECK(countCommand(cmds, QStringLiteral("EXAMINE \"INBOX\"")) == 1);
  CHECK(countCommand(cmds, QStringLiteral("EXAMINE \"기타보관함\"")) == 1);
  server.stop();
  return g_failures;
}
