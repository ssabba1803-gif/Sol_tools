#include "core/ImapClient.h"

#include <QVector>

#include "core/ErrorUtil.h"
#include "core/ImapCommand.h"

bool ImapClient::list(QVector<ImapFolder>* out, QString* err) {
  const QByteArray tag = nextTag();
  QByteArray resp;
  if (!sendLine(imapListLine(tag), &resp, err)) {
    return false;
  }
  if (!finish(tag, resp, QStringLiteral("폴더 목록(LIST)을 가져오지 못했습니다."),
              err)) {
    return false;
  }
  if (out) {
    *out = imapParseList(resp);
  }
  return true;
}

bool ImapClient::examine(const QString& mailbox, qint64* uidValidity,
                         QString* err) {
  const QByteArray tag = nextTag();
  const QByteArray line = imapExamineLine(tag, mailbox);
  if (line.isEmpty()) {
    setErrText(err, QStringLiteral("폴더 이름에 사용할 수 없는 문자가 있습니다."));
    return false;
  }
  QByteArray resp;
  if (!sendLine(line, &resp, err)) {
    return false;
  }
  if (!finish(tag, resp,
              QStringLiteral("폴더를 읽기 전용(EXAMINE)으로 열지 못했습니다."),
              err)) {
    return false;
  }
  qint64 v = 0;
  if (!imapParseUidValidity(resp, &v)) {
    setErrText(err, QStringLiteral("IMAP 응답에 UIDVALIDITY 값이 없습니다."));
    return false;
  }
  if (uidValidity) {
    *uidValidity = v;
  }
  return true;
}

bool ImapClient::uidSearchAll(QVector<quint32>* out, QString* err) {
  const QByteArray tag = nextTag();
  QByteArray resp;
  if (!sendLine(imapUidSearchAllLine(tag), &resp, err)) {
    return false;
  }
  if (!finish(tag, resp,
              QStringLiteral("메일 목록(UID SEARCH)을 가져오지 못했습니다."),
              err)) {
    return false;
  }
  if (out) {
    *out = imapParseSearch(resp);
  }
  return true;
}

bool ImapClient::uidSearchSince(quint32 lastUid, QVector<quint32>* out,
                                QString* err) {
  if (out) {
    out->clear();
  }
  if (lastUid >= 0xFFFFFFFFu) {
    return true;
  }
  const QByteArray tag = nextTag();
  QByteArray resp;
  if (!sendLine(imapUidSearchSinceLine(tag, lastUid + 1), &resp, err)) {
    return false;
  }
  if (!finish(tag, resp,
              QStringLiteral("새 메일 목록(UID SEARCH)을 가져오지 못했습니다."),
              err)) {
    return false;
  }
  const QVector<quint32> all = imapParseSearch(resp);
  if (!out) {
    return true;
  }
  for (const quint32 u : all) {
    if (u > lastUid) {
      out->append(u);
    }
  }
  return true;
}

bool ImapClient::uidFetch(quint32 uid, QByteArray* raw, QString* err) {
  const QByteArray tag = nextTag();
  QByteArray resp;
  if (!sendLine(imapUidFetchLine(tag, uid), &resp, err)) {
    return false;
  }
  if (!finish(tag, resp, QStringLiteral("메일을 가져오지 못했습니다."), err)) {
    return false;
  }
  const QVector<ImapFetchMail> mails = imapParseFetch(resp);
  for (const ImapFetchMail& m : mails) {
    if (m.uid != uid || !m.hasBody) {
      continue;
    }
    if (raw) {
      *raw = m.body;
    }
    return true;
  }
  setErrText(err, QStringLiteral("서버 응답에서 메일 본문(BODY[])을 찾지 "
                                 "못했습니다. (UID %1)")
                      .arg(uid));
  return false;
}

bool ImapClient::appendMessage(const QString& mailbox,
                               const QByteArray& message, QString* err) {
  if (!m_allowAppend) {
    setErrText(err,
               QStringLiteral("읽기 전용 연결에서는 APPEND를 사용할 수 없습니다."));
    return false;
  }
  if (message.isEmpty()) {
    setErrText(err, QStringLiteral("업로드할 메일이 비어 있습니다."));
    return false;
  }
  const QByteArray tag = nextTag();
  const QByteArray head = imapAppendHead(tag, mailbox, message.size());
  if (head.isEmpty()) {
    setErrText(err, QStringLiteral("APPEND 명령을 만들지 못했습니다."));
    return false;
  }
  QByteArray resp;
  if (!sendLiteral(head, message, &resp, err)) {
    return false;
  }
  return finish(tag, resp,
                QStringLiteral("메일 업로드(APPEND)에 실패했습니다."), err);
}
