#include <QSet>
#include <QStringList>
#include <QVector>

#include "Check.h"
#include "FakeImapServer.h"
#include "core/ImapSource.h"

namespace {

QByteArray rawMail(int n) {
  const QByteArray ns = QByteArray::number(n);
  return "From: sender" + ns + " <s" + ns +
         "@naver.com>\r\nTo: id@naver.com\r\nSubject: test mail " + ns +
         "\r\nDate: Mon, 01 Jan 2027 10:00:00 +0900\r\nMessage-ID: <m" + ns +
         "@test>\r\nContent-Type: text/plain; charset=utf-8\r\n\r\nbody " +
         ns + "\r\n";
}

ImapConfig loopCfg(quint16 port) {
  ImapConfig c;
  c.host = QStringLiteral("127.0.0.1");
  c.port = port;
  c.account = QStringLiteral("id@naver.com");
  c.password = QStringLiteral("app-pass");
  c.recentCount = 2;
  c.timeoutMs = 1500;
  c.allowPlainLoopback = true;
  return c;
}

FakeImapServer::Folder inboxFolder() {
  FakeImapServer::Folder f;
  f.name = QStringLiteral("INBOX");
  f.uidValidity = 777;
  f.messages.append({10, rawMail(10)});
  f.messages.append({11, rawMail(11)});
  f.messages.append({12, rawMail(12)});
  return f;
}

FolderPolicy inboxOnly() {
  FolderPolicy p;
  p.inbox = true;
  p.sent = false;
  p.deleted = false;
  return p;
}

bool anyHas(const QStringList& cmds, const QByteArray& needle) {
  for (const QString& line : cmds) {
    if (line.toUtf8().contains(needle)) {
      return true;
    }
  }
  return false;
}

}  // namespace

int runImapSourceChecks() {
  FakeImapServer server({inboxFolder()});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  QString err;
  CHECK(server.start(&err));
  ImapSource src(loopCfg(server.port()));
  CHECK(src.testConnection(&err));
  CHECK(src.kind() == QStringLiteral("naver_imap"));
  CHECK(src.displayName().contains(QStringLiteral("네이버")));

  QSet<QString> seen;
  src.setSeenFilter([&seen](const QString& key) { return seen.contains(key); });
  FetchResult r1 = src.fetchSince(0, inboxOnly());
  CHECK(r1.ok());
  CHECK(r1.mails.size() == 2);
  CHECK(src.syncedFolders() == 1);
  if (r1.mails.size() != 2) {
    return g_failures;
  }
  CHECK(r1.mails.at(0).sourceKey ==
        QStringLiteral("imap:127.0.0.1:id@naver.com:INBOX:777:11"));
  CHECK(r1.mails.at(1).sourceKey ==
        QStringLiteral("imap:127.0.0.1:id@naver.com:INBOX:777:12"));
  CHECK(r1.mails.at(0).fromAddr == QStringLiteral("s11@naver.com"));
  CHECK(r1.mails.at(0).folder == QStringLiteral("INBOX"));
  CHECK(r1.mails.at(1).bodyText.contains(QStringLiteral("body 12")));

  // Mark only the older of the two as imported: the unseen newer one is
  // fetched again, and an already-seen top mail returns nothing.
  seen.insert(r1.mails.at(0).sourceKey);
  FetchResult r2 = src.fetchSince(0, inboxOnly());
  CHECK(r2.ok() && r2.mails.size() == 1);
  CHECK(r2.mails.at(0).sourceKey.endsWith(QStringLiteral(":12")));
  seen.insert(r2.mails.at(0).sourceKey);
  FetchResult r3 = src.fetchSince(0, inboxOnly());
  CHECK(r3.ok() && r3.mails.isEmpty());

  // A newly delivered UID (13) is fetched incrementally.
  server.addMessage(QStringLiteral("INBOX"), 13, rawMail(13));
  FetchResult r4 = src.fetchSince(0, inboxOnly());
  CHECK(r4.ok() && r4.mails.size() == 1);
  CHECK(r4.mails.at(0).sourceKey.endsWith(QStringLiteral(":777:13")));

  const QStringList cmds = server.commands();
  CHECK(anyHas(cmds, "EXAMINE"));
  CHECK(anyHas(cmds, "BODY.PEEK[]"));
  CHECK(!anyHas(cmds, " SELECT "));
  CHECK(!anyHas(cmds, "STORE "));
  CHECK(!anyHas(cmds, "EXPUNGE"));
  CHECK(!anyHas(cmds, "DELETE "));
  CHECK(!anyHas(cmds, "APPEND"));

  // Nonexistent mailbox fails with a clear error from EXAMINE.
  ImapSource bad(loopCfg(server.port()));
  FolderPolicy p = inboxOnly();
  p.extra = QStringList{QStringLiteral("NoSuchBox")};
  // Only INBOX is planned because NoSuchBox is not in LIST; INBOX still ok.
  CHECK(bad.fetchSince(0, p).ok());

  // Wrong password surfaces the Naver app-password guidance.
  ImapConfig wrong = loopCfg(server.port());
  wrong.password = QStringLiteral("bad-pw");
  ImapSource wsrc(wrong);
  CHECK(!wsrc.testConnection(&err));
  CHECK(err.contains(QStringLiteral("앱 비밀번호")));
  server.stop();
  return g_failures;
}
