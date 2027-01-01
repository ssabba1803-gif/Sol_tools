#include "core/ImapClient.h"

#include "core/ErrorUtil.h"
#include "core/ImapCommand.h"

// Sends an APPEND command with a synchronizing literal:
//   C: A001 APPEND "INBOX" {len}\r\n
//   S: + Ready for literal data\r\n
//   C: <exactly len bytes>\r\n
//   S: A001 OK APPEND completed\r\n
// The literal length is the exact byte count of the CRLF-normalized mail.
bool ImapClient::sendLiteral(const QByteArray& head,
                             const QByteArray& literal, QByteArray* resp,
                             QString* err) {
  if (!isConnected()) {
    setErrText(err, QStringLiteral("IMAP 서버에 연결되어 있지 않습니다."));
    return false;
  }
  if (!imapCommandAllowed(head, m_allowAppend)) {
    setErrText(err, QStringLiteral("허용되지 않는 IMAP 명령입니다."));
    return false;
  }
  const int sp = head.indexOf(' ');
  if (sp <= 0) {
    setErrText(err, QStringLiteral("IMAP 명령 형식이 올바르지 않습니다."));
    return false;
  }
  const QByteArray tag = head.left(sp);
  if (!writeAll(head + QByteArrayLiteral("\r\n"), err)) {
    return false;
  }
  QByteArray first;
  if (!readLogicalLine(&first, err)) {
    return false;
  }
  const bool continuation = first.startsWith("+");
  resp->clear();
  resp->append(first);
  if (continuation) {
    return sendAfterContinuation(tag, literal, resp, err);
  }
  // The server answered before accepting the literal (for example a tagged
  // NO such as over quota); collect its reply without sending the payload.
  const bool tagged = first.startsWith(tag + QByteArrayLiteral(" "));
  return tagged ? true : readReplyInto(tag, resp, err);
}

bool ImapClient::sendAfterContinuation(const QByteArray& tag,
                                       const QByteArray& literal,
                                       QByteArray* resp, QString* err) {
  if (!writeAll(literal, err)) {
    return false;
  }
  if (!writeAll(QByteArrayLiteral("\r\n"), err)) {
    return false;
  }
  return readReply(tag, resp, err);
}
