#include <QByteArray>

#include "Check.h"
#include "core/ImapCommand.h"
#include "core/ImapParse.h"

namespace {

void injectionCases() {
  CHECK(imapSafeText(QStringLiteral("id@naver.com")));
  CHECK(!imapSafeText(QStringLiteral("id\r\nLOGOUT")));
  CHECK(!imapSafeText(QStringLiteral("pw\n")));
  CHECK(imapQuote(QStringLiteral("INBOX")) == QByteArray("\"INBOX\""));
  CHECK(imapQuote(QStringLiteral("a\"b\\c")) ==
        QByteArray("\"a\\\"b\\\\c\""));
  CHECK(imapQuote(QStringLiteral("x\r\nSTORE")).isEmpty());
  CHECK(imapLoginLine("A1", QStringLiteral("id\r\nLOGOUT"),
                      QStringLiteral("pw"))
            .isEmpty());
  CHECK(imapLoginLine("A1", QStringLiteral("id"),
                      QStringLiteral("pw\r\nA9 EXPUNGE"))
            .isEmpty());
  CHECK(imapExamineLine("A2", QStringLiteral("INBOX\r\nSTORE")).isEmpty());
  CHECK(imapExamineLine("A2", QStringLiteral("INBOX\n")).isEmpty());
  CHECK(imapAppendHead("A3", QStringLiteral("INBOX\r\nX"), 5).isEmpty());
  CHECK(imapLoginLine("bad tag", QStringLiteral("u"), QStringLiteral("p"))
            .isEmpty());
}

void commandFormatCases() {
  CHECK(imapLoginLine("A1", QStringLiteral("id@naver.com"),
                      QStringLiteral("pw")) ==
        QByteArray("A1 LOGIN \"id@naver.com\" \"pw\""));
  CHECK(imapExamineLine("A2", QStringLiteral("INBOX")) ==
        QByteArray("A2 EXAMINE \"INBOX\""));
  CHECK(imapUidSearchAllLine("A3") == QByteArray("A3 UID SEARCH ALL"));
  CHECK(imapUidSearchSinceLine("A4", 10) ==
        QByteArray("A4 UID SEARCH UID 10:*"));
  CHECK(imapUidFetchLine("A5", 42) ==
        QByteArray("A5 UID FETCH 42 (UID BODY.PEEK[])"));
  CHECK(imapAppendHead("A6", QStringLiteral("INBOX"), 5) ==
        QByteArray("A6 APPEND \"INBOX\" {5}"));
  CHECK(imapAppendHead("A6", QStringLiteral("INBOX"), 0).isEmpty());
  CHECK(imapLogoutLine("A7") == QByteArray("A7 LOGOUT"));
  CHECK(imapListLine("A8") == QByteArray("A8 LIST \"\" \"*\""));
}

void whitelistCases() {
  CHECK(imapCommandAllowed("A1 LOGIN \"u\" \"p\"", false));
  CHECK(imapCommandAllowed("A1 LIST \"\" \"*\"", false));
  CHECK(imapCommandAllowed("A1 EXAMINE \"INBOX\"", false));
  CHECK(imapCommandAllowed("A1 UID SEARCH ALL", false));
  CHECK(imapCommandAllowed("A1 UID FETCH 5 (UID BODY.PEEK[])", false));
  CHECK(imapCommandAllowed("A1 LOGOUT", false));
  CHECK(imapCommandAllowed("A1 NOOP", false));
  CHECK(!imapCommandAllowed("A1 SELECT \"INBOX\"", false));
  CHECK(!imapCommandAllowed("A1 STORE 1 +FLAGS (\\Seen)", true));
  CHECK(!imapCommandAllowed("A1 EXPUNGE", true));
  CHECK(!imapCommandAllowed("A1 DELETE \"INBOX\"", true));
  CHECK(!imapCommandAllowed("A1 UID STORE 5 +FLAGS (\\Deleted)", true));
  CHECK(!imapCommandAllowed("A1 UID COPY 5 Trash", true));
  CHECK(!imapCommandAllowed("A1 UID EXPUNGE 5", true));
  CHECK(!imapCommandAllowed("A1 APPEND \"INBOX\" {5}", false));
  CHECK(imapCommandAllowed("A1 APPEND \"INBOX\" {5}", true));
  CHECK(!imapCommandAllowed("A1 CREATE \"x\"", true));
  CHECK(!imapCommandAllowed("A1 LOGIN \"u\" \"p\"\r\nA2 EXPUNGE", true));
  CHECK(!imapCommandAllowed("", false));
}

void listCases() {
  const QByteArray resp =
      "* LIST (\\HasNoChildren \\Sent) \"/\" \"Sent\"\r\n"
      "* LIST () \"/\" \"INBOX\"\r\n"
      "* LIST (\\NoSelect) NIL {5}\r\n&1Vw-\r\n"
      "A1 OK LIST completed\r\n";
  const QVector<ImapFolder> folders = imapParseList(resp);
  CHECK(folders.size() == 3);
  if (folders.size() != 3) {
    return;
  }
  CHECK(folders.at(0).rawName == QStringLiteral("Sent"));
  CHECK(folders.at(0).name == QStringLiteral("Sent"));
  CHECK(folders.at(0).flags.contains(QStringLiteral("\\Sent")));
  CHECK(folders.at(0).delimiter == QStringLiteral("/"));
  CHECK(folders.at(1).name == QStringLiteral("INBOX"));
  CHECK(folders.at(2).delimiter.isEmpty());
  CHECK(folders.at(2).rawName == QStringLiteral("&1Vw-"));
  CHECK(folders.at(2).name == QStringLiteral("한"));
}

void validityAndSearchCases() {
  qint64 v = 0;
  CHECK(imapParseUidValidity(
      "* OK [UIDVALIDITY 3857529045] UIDs valid\r\n"
      "A2 OK [READ-ONLY] EXAMINE completed\r\n",
      &v));
  CHECK(v == 3857529045LL);
  CHECK(!imapParseUidValidity("A2 OK EXAMINE completed\r\n", &v));
  const QVector<quint32> hits = imapParseSearch(
      "* SEARCH 7 2 4 2\r\nA3 OK UID SEARCH completed\r\n");
  CHECK(hits.size() == 3);
  CHECK(hits.contains(2) && hits.contains(4) && hits.contains(7));
  CHECK(imapParseSearch("* SEARCH\r\nA3 OK done\r\n").isEmpty());
}



}  // namespace

int runImapParseChecks() {
  injectionCases();
  commandFormatCases();
  whitelistCases();
  listCases();
  validityAndSearchCases();
  return g_failures;
}
