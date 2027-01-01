
#include "Check.h"
#include "core/ImapConfig.h"
#include "core/ImapParse.h"
#include "core/ImapRestoreUtil.h"
#include "core/Sha256.h"

namespace {

void utf7Cases() {
  CHECK(imapDecodeUtf7(QStringLiteral("INBOX")) ==
        QStringLiteral("INBOX"));
  CHECK(imapDecodeUtf7(QStringLiteral("&1Vw-")) == QStringLiteral("한"));
  CHECK(imapDecodeUtf7(QStringLiteral("&-")) == QStringLiteral("&"));
  CHECK(imapDecodeUtf7(QStringLiteral("A&-B")) == QStringLiteral("A&B"));
  CHECK(imapDecodeUtf7(QStringLiteral("plain&")) ==
        QStringLiteral("plain&"));
}

void configCases() {
  ImapConfig c;
  CHECK(c.host == QStringLiteral("imap.naver.com"));
  CHECK(c.port == 993);
  CHECK(c.recentCount == 100);
  c.account = QStringLiteral("id@naver.com");
  c.password = QStringLiteral("app-pass");
  QString err;
  CHECK(imapConfigValid(c, &err));
  ImapConfig noPw = c;
  noPw.password.clear();
  CHECK(!imapConfigValid(noPw, &err));
  CHECK(err.contains(QStringLiteral("앱 비밀번호")));
  ImapConfig noUser = c;
  noUser.account.clear();
  CHECK(!imapConfigValid(noUser, &err));
  ImapConfig inj = c;
  inj.account = QStringLiteral("id\r\nLOGOUT");
  CHECK(!imapConfigValid(inj, &err));
  inj = c;
  inj.password = QStringLiteral("pw\r\nSTORE");
  CHECK(!imapConfigValid(inj, &err));
  ImapConfig badPort = c;
  badPort.port = 0;
  CHECK(!imapConfigValid(badPort, &err));
  CHECK(imapHostIsLoopback(QStringLiteral("127.0.0.1")));
  CHECK(imapHostIsLoopback(QStringLiteral("LOCALHOST")));
  CHECK(!imapHostIsLoopback(QStringLiteral("imap.naver.com")));
}

void sourceKeyCases() {
  const QString k = imapSourceKey(QStringLiteral("imap.naver.com"),
                                  QStringLiteral("ID@naver.com"),
                                  QStringLiteral("INBOX"), 123, 45);
  CHECK(k == QStringLiteral("imap:imap.naver.com:id@naver.com:INBOX:123:45"));
  CHECK(imapSourceKey(QStringLiteral("imap.naver.com"),
                      QStringLiteral("id@naver.com"),
                      QStringLiteral("inbox"), 123, 45) == k);
  CHECK(imapSourceKey(QStringLiteral("imap.naver.com"),
                      QStringLiteral("id@naver.com"), QStringLiteral("INBOX"),
                      123, 46) != k);
  CHECK(imapSourceKey(QStringLiteral("imap.naver.com"),
                      QStringLiteral("id@naver.com"), QStringLiteral("INBOX"),
                      124, 45) != k);
  CHECK(imapSourceKey(QStringLiteral("imap.naver.com"),
                      QStringLiteral("id@naver.com"), QStringLiteral("Sent"),
                      123, 45) != k);
  CHECK(imapSourceKey(QStringLiteral("other.host"),
                      QStringLiteral("id@naver.com"), QStringLiteral("INBOX"),
                      123, 45) != k);
  CHECK(imapSourceKey(QStringLiteral("imap.naver.com"),
                      QStringLiteral("b@naver.com"), QStringLiteral("INBOX"),
                      123, 45) != k);
  CHECK(imapSourceKey(QStringLiteral("imap.naver.com"),
                      QStringLiteral("id@naver.com"),
                      QStringLiteral("a:b"), 1, 2) !=
        imapSourceKey(QStringLiteral("imap.naver.com"),
                      QStringLiteral("id@naver.com"),
                      QStringLiteral("a%3Ab"), 1, 2));
  CHECK(imapPasswordKey(QStringLiteral("imap.naver.com"),
                        QStringLiteral("ID@naver.com")) ==
        QStringLiteral("imap:naver:imap.naver.com:id@naver.com"));
}

void crlfCases() {
  CHECK(imapNormalizeCrlf("a\nb\r\nc\rd") == "a\r\nb\r\nc\r\nd");
  CHECK(imapNormalizeCrlf("x\r\n\r\ny") == "x\r\n\r\ny");
  CHECK(imapNormalizeCrlf("").isEmpty());
  const QByteArray raw =
      "Subject: t\r\nMessage-ID: <Msg-1@Naver.Com>\r\n\r\nbody\n";
  CHECK(imapRestoreIdentity(raw) ==
        QStringLiteral("mid:<msg-1@naver.com>"));
  const QByteArray noId = "Subject: t\r\n\r\nbody\n";
  CHECK(imapRestoreIdentity(noId) ==
        QStringLiteral("sha:") + sha256util::sha256Hex(noId));
  ImapConfig c;
  c.account = QStringLiteral("id@naver.com");
  const QString k1 =
      imapRestoreJournalKey(c, QStringLiteral("mid:<a@b>"));
  CHECK(k1.contains(QStringLiteral(":INBOX:")));
  ImapConfig c2 = c;
  c2.account = QStringLiteral("other@naver.com");
  CHECK(imapRestoreJournalKey(c2, QStringLiteral("mid:<a@b>")) != k1);
}


}  // namespace

int runImapUtilChecks() {
  utf7Cases();
  configCases();
  sourceKeyCases();
  crlfCases();
  return g_failures;
}
