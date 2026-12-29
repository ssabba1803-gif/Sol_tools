#include "core/ImapSource.h"

#include <QSslSocket>
#include "core/ErrorUtil.h"
#include "core/ImapNet.h"

namespace {

void abortSock(QSslSocket* sock) {
  sock->abort();
  sock->deleteLater();
}

bool beginStartTls(QSslSocket* sock, QString* msg) {
  sock->write("a0 STARTTLS\r\n");
  sock->flush();
  QByteArray resp;
  const bool got =
      imapnet::waitResponse(sock, "a0", imapnet::kIoTimeoutMs, &resp);
  const QByteArray status = imapnet::taggedStatus(resp, "a0");
  if (!got || status != "OK") {
    *msg = QStringLiteral(
        "STARTTLS를 시작하지 못해 평문 로그인을 중단했습니다.");
    return false;
  }
  sock->startClientEncryption();
  if (!imapnet::waitEncrypted(sock, imapnet::kIoTimeoutMs)) {
    *msg = QStringLiteral(
        "STARTTLS 보안 연결에 실패해 평문 로그인을 중단했습니다.");
    return false;
  }
  return true;
}

}  // namespace

bool ImapSource::loginOnceInner(QString* err) {
  auto fail = [this, err](const QString& msg, bool lock, bool auth) {
    m_lastError = msg;
    if (lock) {
      m_locked = true;
      setImapLockedPersisted(m_host, m_user, true);
    }
    if (auth) {
      m_state = ImapAuthState::AuthFailed;
    }
    if (err) {
      *err = msg;
    }
    return false;
  };
  if (!m_locked) {
    m_locked = imapLockedPersisted(m_host, m_user);
  }
  if (m_locked) {
    m_state = ImapAuthState::AuthFailed;
    return fail(
        QStringLiteral("인증 실패로 잠금 상태입니다. 새 비밀번호를 입력하세요."),
        false, false);
  }
  if (!m_secValid) {
    return fail(QStringLiteral(
        "허용되지 않는 보안 모드입니다 (ssl/starttls만 허용, "
        "none은 로컬 호스트 전용). 연결을 거부합니다."), false, false);
  }
  if (m_host.isEmpty() || m_user.isEmpty()) {
    m_state = ImapAuthState::NeedsPassword;
    return fail(QStringLiteral("IMAP 서버/계정이 설정되지 않았습니다."), false,
                false);
  }
  const QString pwd = storedPassword();
  if (pwd.isEmpty()) {
    m_state = ImapAuthState::NeedsPassword;
    return fail(QStringLiteral("비밀번호가 저장되어 있지 않습니다."), false,
                false);
  }
  ++m_attempts;
  auto* sock = new QSslSocket();
  const bool useSsl = m_sec == ImapSecurity::Ssl;
  const bool useStartTls = m_sec == ImapSecurity::StartTls;
  if (useSsl) {
    sock->connectToHostEncrypted(m_host, quint16(m_port));
  } else {
    sock->connectToHost(m_host, quint16(m_port));
  }
  if (!imapnet::waitConnected(sock, useSsl, imapnet::kIoTimeoutMs)) {
    abortSock(sock);
    return fail(QStringLiteral("IMAP 서버 연결 실패"), false, false);
  }
  QByteArray resp;
  const bool greeted =
      imapnet::waitResponse(sock, QByteArray(), imapnet::kIoTimeoutMs, &resp) &&
      resp.trimmed().startsWith("* OK");
  if (!greeted) {
    abortSock(sock);
    return fail(QStringLiteral("IMAP 인사 응답 없음"), false, false);
  }
  QString tlsMsg;
  if (useStartTls && !beginStartTls(sock, &tlsMsg)) {
    abortSock(sock);
    return fail(tlsMsg, false, false);
  }
  sock->write(QByteArray("a1 LOGIN ") + imapnet::quote(m_user) +
              QByteArray(" ") + imapnet::quote(pwd) + QByteArray("\r\n"));
  sock->flush();
  QByteArray loginResp;
  const bool got =
      imapnet::waitResponse(sock, "a1", imapnet::kIoTimeoutMs, &loginResp);
  sock->write("a2 LOGOUT\r\n");
  sock->disconnectFromHost();
  sock->deleteLater();
  const QByteArray status = imapnet::taggedStatus(loginResp, "a1");
  if (got && status == "OK") {
    m_state = ImapAuthState::Ok;
    m_locked = false;
    m_lastError.clear();
    setImapLockedPersisted(m_host, m_user, false);
    return true;
  }
  // LOGIN was sent: EVERY non-OK outcome (timeout, disconnect, malformed
  // reply) locks the account to prevent retry-based lockout.
  const bool silent = !got || loginResp.trimmed().isEmpty();
  const QString why = silent
      ? QStringLiteral("인증 실패 — 로그인 응답 시간 초과/연결 끊김. "
                       "재시도 중단 (1회 시도).")
      : QStringLiteral("인증 실패 — 재시도 중단 (1회 시도). "
                       "비밀번호를 확인하세요.");
  return fail(why, true, true);
}
