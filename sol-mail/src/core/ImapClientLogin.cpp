#include "core/ImapClient.h"

#include "core/ErrorUtil.h"
#include "core/ImapCommand.h"

QString ImapClient::redact(const QString& text) const {
  QString t = text;
  if (!m_cfg.password.isEmpty()) {
    t.replace(m_cfg.password, QStringLiteral("***"));
  }
  return t;
}

void ImapClient::fail(QString* err, const QString& msg) {
  m_err = msg;
  m_broken = true;
  setErrText(err, msg);
}

bool ImapClient::login(QString* err) {
  if (!isConnected()) {
    setErrText(err, QStringLiteral("IMAP 서버에 연결되어 있지 않습니다."));
    return false;
  }
  const QByteArray tag = nextTag();
  QByteArray line =
      imapLoginLine(tag, m_cfg.account.trimmed(), m_cfg.password);
  if (line.isEmpty()) {
    setErrText(err, QStringLiteral("아이디 또는 앱 비밀번호에 사용할 수 없는 "
                                   "문자가 있습니다."));
    return false;
  }
  QByteArray resp;
  const bool io = sendLine(line, &resp, err);
  line.fill('x');
  if (!io) {
    return false;
  }
  return finish(tag, resp,
                QStringLiteral("네이버 로그인에 실패했습니다. 2단계 인증 사용 시 "
                               "앱 비밀번호가 필요하며, 네이버 메일 환경설정 → "
                               "POP3/IMAP 설정에서 IMAP을 켜야 합니다."),
                err);
}

bool ImapClient::finish(const QByteArray& tag, const QByteArray& resp,
                        const QString& context, QString* err) const {
  QString text;
  if (imapReplyOk(resp, tag, &text)) {
    return true;
  }
  QString msg = context;
  if (!text.trimmed().isEmpty()) {
    msg += QStringLiteral(" (서버: %1)").arg(text.trimmed());
  }
  setErrText(err, redact(msg));
  return false;
}

QByteArray ImapClient::nextTag() {
  ++m_tagSeq;
  return QByteArrayLiteral("A") +
         QByteArray::number(m_tagSeq).rightJustified(3, '0');
}

void ImapClient::logout() {
  if (!isConnected()) {
    close();
    return;
  }
  const QByteArray tag = nextTag();
  QByteArray resp;
  QString ignored;
  sendLine(imapLogoutLine(tag), &resp, &ignored);
  close();
}
