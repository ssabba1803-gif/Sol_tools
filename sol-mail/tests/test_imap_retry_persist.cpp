#include <QMap>
#include <QSet>
#include <QStringList>
#include <QVector>

#include "Check.h"
#include "FakeImapServer.h"
#include "core/ImapSource.h"

namespace {

QByteArray persistMail(int n) {
  const QByteArray ns = QByteArray::number(n);
  return "From: s" + ns + " <s" + ns + "@naver.com>\r\nTo: id@naver.com\r\n"
         "Subject: mail " + ns + "\r\nMessage-ID: <m" + ns + "@test>\r\n"
         "Content-Type: text/plain; charset=utf-8\r\n\r\nbody " + ns + "\r\n";
}

ImapConfig persistCfg(quint16 port, int recent) {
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

FolderPolicy persistPolicy() {
  FolderPolicy p;
  p.inbox = true;
  p.sent = false;
  p.deleted = false;
  return p;
}

bool hasUid(const FetchResult& r, const QString& suffix) {
  for (const RawMail& m : r.mails) {
    if (m.sourceKey.endsWith(suffix)) {
      return true;
    }
  }
  return false;
}

}  // namespace

// The retry list survives a fresh ImapSource (each app sync builds one) via
// the failed-UID store callbacks, and clears once the UID is fetched.
int runImapRetryPersistChecks() {
  FakeImapServer::Folder inbox;
  inbox.name = QStringLiteral("INBOX");
  inbox.uidValidity = 777;
  inbox.messages.append({10, persistMail(10)});
  inbox.messages.append({11, persistMail(11)});
  inbox.messages.append({12, persistMail(12)});
  FakeImapServer server({inbox});
  server.setAuth(QStringLiteral("id@naver.com"), QStringLiteral("app-pass"));
  server.setFailFetchUid(11);
  QString err;
  CHECK(server.start(&err));
  const ImapConfig cfg = persistCfg(server.port(), 3);
  const QString box = QStringLiteral("INBOX");
  const QString metaKey = imapRetryMetaKey(cfg.host, cfg.account, box);
  QMap<QString, QString> meta;
  const auto load = [&meta, cfg](const QString& mailbox, qint64 uidValidity) {
    return imapRetryDecode(
        meta.value(imapRetryMetaKey(cfg.host, cfg.account, mailbox)),
        uidValidity);
  };
  const auto save = [&meta, cfg](const QString& mailbox, qint64 uidValidity,
                                 const QStringList& uids) {
    meta.insert(imapRetryMetaKey(cfg.host, cfg.account, mailbox),
                imapRetryEncode(uidValidity, uids));
  };
  QSet<QString> seen;
  const auto seenFn = [&seen](const QString& key) {
    return seen.contains(key);
  };
  {
    ImapSource first(cfg);
    first.setSeenFilter(seenFn);
    first.setFailedUidStore(load, save);
    FetchResult r1 = first.fetchSince(0, persistPolicy());
    CHECK(r1.failed == 1 && r1.mails.size() == 2);
    for (const RawMail& m : r1.mails) {
      seen.insert(m.sourceKey);
    }
  }
  CHECK(meta.value(metaKey) == QStringLiteral("777|11"));

  server.addMessage(box, 13, persistMail(13));
  server.setFailFetchUid(0);
  {
    ImapSource second(cfg);
    second.setSeenFilter(seenFn);
    second.setFailedUidStore(load, save);
    FetchResult r2 = second.fetchSince(0, persistPolicy());
    CHECK(r2.ok());
    CHECK(r2.mails.size() == 2);
    CHECK(hasUid(r2, QStringLiteral(":777:11")));
    CHECK(hasUid(r2, QStringLiteral(":777:13")));
  }
  CHECK(meta.value(metaKey).isEmpty());

  // Codec: uidValidity mismatch invalidates the stored list.
  CHECK(imapRetryDecode(QStringLiteral("777|11,12"), 777) ==
        (QStringList{QStringLiteral("11"), QStringLiteral("12")}));
  CHECK(imapRetryDecode(QStringLiteral("777|11"), 778).isEmpty());
  CHECK(imapRetryEncode(777, QStringList()).isEmpty());
  server.stop();
  return g_failures;
}
