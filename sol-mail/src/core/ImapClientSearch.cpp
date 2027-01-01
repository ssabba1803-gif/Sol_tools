#include "core/ImapClient.h"

#include "core/ErrorUtil.h"
#include "core/ImapCommand.h"

// Read-only existence check used before APPEND: does the opened folder
// already hold a mail with this Message-ID? (UID SEARCH HEADER is inside the
// read-only whitelist; EXAMINE must have opened the folder first.)
bool ImapClient::uidSearchMessageId(const QString& messageId,
                                    QVector<quint32>* out, QString* err) {
  if (out) {
    out->clear();
  }
  const QByteArray tag = nextTag();
  const QByteArray line = imapUidSearchMessageIdLine(tag, messageId);
  if (line.isEmpty()) {
    setErrText(err,
               QStringLiteral("Message-ID에 사용할 수 없는 문자가 있습니다."));
    return false;
  }
  QByteArray resp;
  if (!sendLine(line, &resp, err)) {
    return false;
  }
  if (!finish(tag, resp,
              QStringLiteral("서버의 기존 메일을 확인하지 못했습니다."), err)) {
    return false;
  }
  if (out) {
    *out = imapParseSearch(resp);
  }
  return true;
}
