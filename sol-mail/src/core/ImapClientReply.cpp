#include "core/ImapClient.h"

#include "core/ErrorUtil.h"
#include "core/ImapCommand.h"

namespace {

const qint64 kMaxLiteralBytes = 64LL * 1024 * 1024;
const qint64 kMaxResponseBytes = 96LL * 1024 * 1024;

// Returns the literal byte count when the line ends with "{n}" or "{n+}".
qint64 trailingLiteral(const QByteArray& part) {
  if (part.size() < 4 || !part.endsWith(QByteArrayLiteral("\r\n"))) {
    return -1;
  }
  const QByteArray body = part.left(part.size() - 2);
  if (body.isEmpty() || body.at(body.size() - 1) != '}') {
    return -1;
  }
  const int open = body.lastIndexOf('{');
  if (open < 0) {
    return -1;
  }
  QByteArray num = body.mid(open + 1, body.size() - open - 2);
  if (num.endsWith('+')) {
    num.chop(1);
  }
  if (num.isEmpty()) {
    return -1;
  }
  for (const char c : num) {
    if (c < '0' || c > '9') {
      return -1;
    }
  }
  bool ok = false;
  const qint64 v = num.toLongLong(&ok);
  return ok && v >= 0 ? v : -1;
}

}  // namespace

bool ImapClient::readLogicalLine(QByteArray* out, QString* err) {
  QByteArray line;
  for (;;) {
    QByteArray part;
    if (!takeLine(&part, err)) {
      return false;
    }
    const qint64 lit = trailingLiteral(part);
    line += part;
    if (lit < 0) {
      break;
    }
    if (lit > kMaxLiteralBytes) {
      fail(err, QStringLiteral("메일 본문이 너무 큽니다(64MB 초과)."));
      return false;
    }
    while (m_rx.size() < lit) {
      if (!fillMore(err)) {
        return false;
      }
    }
    line += m_rx.left(int(lit));
    m_rx.remove(0, int(lit));
    if (line.size() > kMaxResponseBytes) {
      fail(err, QStringLiteral("IMAP 응답이 너무 큽니다."));
      return false;
    }
  }
  *out = line;
  return true;
}

bool ImapClient::readReply(const QByteArray& tag, QByteArray* resp,
                           QString* err) {
  resp->clear();
  return readReplyInto(tag, resp, err);
}

bool ImapClient::readReplyInto(const QByteArray& tag, QByteArray* resp,
                               QString* err) {
  for (;;) {
    QByteArray line;
    if (!readLogicalLine(&line, err)) {
      return false;
    }
    resp->append(line);
    if (resp->size() > kMaxResponseBytes) {
      fail(err, QStringLiteral("IMAP 응답이 너무 큽니다."));
      return false;
    }
    if (line.startsWith("* BYE")) {
      fail(err, QStringLiteral("IMAP 서버가 연결을 종료했습니다: %1")
                    .arg(redact(QString::fromUtf8(line).trimmed())));
      return false;
    }
    if (line.startsWith(tag + QByteArrayLiteral(" "))) {
      return true;
    }
  }
}

bool ImapClient::sendLine(const QByteArray& line, QByteArray* resp,
                          QString* err) {
  if (!isConnected()) {
    setErrText(err, QStringLiteral("IMAP 서버에 연결되어 있지 않습니다."));
    return false;
  }
  if (!imapCommandAllowed(line, m_allowAppend)) {
    setErrText(err, QStringLiteral("허용되지 않는 IMAP 명령입니다."));
    return false;
  }
  const int sp = line.indexOf(' ');
  if (sp <= 0) {
    setErrText(err, QStringLiteral("IMAP 명령 형식이 올바르지 않습니다."));
    return false;
  }
  const QByteArray tag = line.left(sp);
  if (!writeAll(line + QByteArrayLiteral("\r\n"), err)) {
    return false;
  }
  return readReply(tag, resp, err);
}
