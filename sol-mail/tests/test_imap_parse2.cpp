#include <QByteArray>

#include "Check.h"
#include "core/ImapParse.h"

namespace {

void fetchCases() {
  const QByteArray body =
      "Subject: hi\r\n\r\nline1\r\nA001 OK fake tagged line\r\nline2\r\n";
  const QByteArray resp =
      "* 3 FETCH (UID 77 BODY[] {" + QByteArray::number(body.size()) +
      "}\r\n" + body + ")\r\nA003 OK UID FETCH completed\r\n";
  const QVector<ImapFetchMail> mails = imapParseFetch(resp);
  CHECK(mails.size() == 1);
  if (mails.size() != 1) {
    return;
  }
  CHECK(mails.at(0).uid == 77);
  CHECK(mails.at(0).hasBody);
  CHECK(mails.at(0).body == body);
  const QVector<ImapFetchMail> noBody = imapParseFetch(
      "* 4 FETCH (UID 55 FLAGS (\\Seen))\r\nA1 OK done\r\n");
  CHECK(noBody.size() == 1);
  CHECK(noBody.at(0).uid == 55 && !noBody.at(0).hasBody);
}

void replyOkCases() {
  QString text;
  CHECK(imapReplyOk("A001 OK LOGIN completed\r\n", "A001", &text));
  CHECK(text.contains(QStringLiteral("LOGIN completed")));
  CHECK(!imapReplyOk("A001 NO [AUTHENTICATIONFAILED] bad\r\n", "A001",
                     &text));
  CHECK(text.contains(QStringLiteral("AUTHENTICATIONFAILED")));
  // A literal body may contain a fake tagged OK line; only the last tagged
  // line counts.
  const QByteArray fakeBody = "\r\nA001 OK fake";
  const QByteArray tricky =
      "* 1 FETCH (UID 1 BODY[] {" + QByteArray::number(fakeBody.size()) +
      "}\r\n" + fakeBody + ")\r\nA001 NO nope\r\n";
  CHECK(!imapReplyOk(tricky, "A001", &text));
  CHECK(text == QStringLiteral("nope"));
  CHECK(!imapReplyOk("A002 OK other\r\n", "A001", &text));
}
}  // namespace

int runImapParseExtraChecks() {
  fetchCases();
  replyOkCases();
  return g_failures;
}
