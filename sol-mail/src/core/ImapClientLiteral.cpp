#include "core/ImapClient.h"

#include "core/ErrorUtil.h"
#include "core/ImapCommand.h"

// Sends an APPEND command with a synchronizing literal:
//   C: A001 APPEND "INBOX" {len}\r\n
//   S: + Ready for literal data\r\n
//   C: <exactly len bytes>\r\n
//   S: A001 OK APPEND completed\r\n
// The literal length is the exact byte count of the CRLF-normalized mail.
namespace {
const qint64 kMaxReplyBytes = 96LL * 1024 * 1024;
}  // namespace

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
  resp->clear();
  for (;;) {
    QByteArray line;
    if (!readLogicalLine(&line, err)) {
      return false;
    }
    resp->append(line);
    if (resp->size() > kMaxReplyBytes) {
      fail(err, QStringLiteral("IMAP 응답이 너무 큽니다."));
      return false;
    }
    if (line.startsWith("* BYE")) {
      fail(err, QStringLiteral("IMAP 서버가 연결을 종료했습니다: %1")
                    .arg(redact(QString::fromUtf8(line).trimmed())));
      return false;
    }
    // Untagged lines ("* ...") may arrive before the continuation; keep
    // reading until "+" or a tagged reply so the literal is never missed.
    if (line.startsWith("+")) {
      return sendAfterContinuation(tag, literal, resp, err);
    }
    if (line.startsWith(tag + QByteArrayLiteral(" "))) {
      return true;
    }
  }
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
  // Keep the untagged lines collected before the continuation in resp.
  return readReplyInto(tag, resp, err);
}
