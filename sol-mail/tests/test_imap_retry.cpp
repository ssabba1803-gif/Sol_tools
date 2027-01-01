#include <QMap>
#include <QSet>
#include <QStringList>
#include <QVector>

#include "Check.h"
#include "FakeImapServer.h"
#include "core/ImapSource.h"

namespace {

QByteArray mailText(int n) {
  const QByteArray ns = QByteArray::number(n);
  return "From: s" + ns + " <s" + ns + "@naver.com>\r\nTo: id@naver.com\r\n"
         "Subject: mail " + ns + "\r\nMessage-ID: <m" + ns + "@test>\r\n"
         "Content-Type: text/plain; charset=utf-8\r\n\r\nbody " + ns + "\r\n";
}

ImapConfig retryCfg(quint16 port, int recent) {
  ImapConfig c;
  c.host = QStringLiteral("127.0.0.1");
  c.port = port;
  c.account = QStringLiteral("id@naver.com");
  c.password = QStringLiteral("app-pass");
  c.recentCount = recent;
  c.timeoutMs = 1500;
  c.allowPlainLoopback = true;
  return c;
}

FolderPolicy inboxOnly() {
  FolderPolicy p;
  p.inbox = true;
  p.sent = false;
  p.deleted = false;
  return p;
}

int countFetch(const QStringList& cmds, const QString& needle) {
  int n = 0;
  for (const QString& line : cmds) {
    if (line.contains(needle)) {
      ++n;
    }
  }
  return n;
}

bool hasKeyEnding(const FetchResult& r, const QString& suffix) {
  for (const RawMail& m : r.mails) {
    if (m.sourceKey.endsWith(suffix)) {
      return true;
    }
  }
  return false;
}

void markSeen(const FetchResult& r, QSet<QString>* seen) {
  for (const RawMail& m : r.mails) {
    seen->insert(m.sourceKey);
  }
}

}  // namespace

// Min MEDIUM: a UID whose FETCH failed once must be retried even after the
// recentCount window slid past it because newer mail arrived.
int runImapRetryOutOfWindowChecks() {
  FakeImapServer::Folder inbox;
  inbox.name = QStringLiteral("INBOX");
  inbox.uidValidity = 777;
  inbox.messages.append({10, mailText(10)});
  inbox.messages.append({11, mailText(11)});
  inbox.messages.append({12, mailText(12)});
  FakeImapServer server({inbox});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  server.setFailFetchUid(11);
  QString err;
  CHECK(server.start(&err));
  ImapSource src(retryCfg(server.port(), 3));
  QSet<QString> seen;
  src.setSeenFilter([&seen](const QString& key) { return seen.contains(key); });

  FetchResult r1 = src.fetchSince(0, inboxOnly());
  CHECK(!r1.ok());
  CHECK(r1.failed == 1);
  CHECK(r1.mails.size() == 2);
  markSeen(r1, &seen);
  CHECK(src.failedUidCount(QStringLiteral("INBOX"), 777) == 1);

  // One newer mail (UID 13) moves the recentCount=3 window off UID 11.
  server.addMessage(QStringLiteral("INBOX"), 13, mailText(13));
  server.setFailFetchUid(0);
  FetchResult r2 = src.fetchSince(0, inboxOnly());
  CHECK(r2.ok());
  CHECK(r2.failed == 0);
  CHECK(r2.mails.size() == 2);
  CHECK(hasKeyEnding(r2, QStringLiteral(":777:11")));
  CHECK(hasKeyEnding(r2, QStringLiteral(":777:13")));
  markSeen(r2, &seen);
  CHECK(src.failedUidCount(QStringLiteral("INBOX"), 777) == 0);
  CHECK(countFetch(server.commands(), QStringLiteral("UID FETCH 11")) == 2);

  FetchResult r3 = src.fetchSince(0, inboxOnly());
  CHECK(r3.ok() && r3.mails.isEmpty());
  CHECK(countFetch(server.commands(), QStringLiteral("UID FETCH 11")) == 2);
  server.stop();
  return g_failures;
}
