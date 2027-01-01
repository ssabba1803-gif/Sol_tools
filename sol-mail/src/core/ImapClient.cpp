#include "core/ImapClient.h"

#include <QAbstractSocket>
#include <QList>
#include <QSslError>
#include <QSslSocket>
#include <QTcpSocket>

#include "core/ErrorUtil.h"

ImapClient::ImapClient(const ImapConfig& cfg, bool allowAppend)
    : m_cfg(cfg), m_allowAppend(allowAppend) {
  m_cfg.timeoutMs = qBound(500, m_cfg.timeoutMs, 120000);
}

ImapClient::~ImapClient() {
  close();
}

bool ImapClient::isConnected() const {
  if (!m_sock || m_broken) {
    return false;
  }
  return m_sock->state() == QAbstractSocket::ConnectedState;
}

void ImapClient::close() {
  if (m_sock) {
    m_sock->abort();
    delete m_sock;
  }
  m_sock = nullptr;
  m_ssl = nullptr;
  m_rx.clear();
  m_broken = false;
}

bool ImapClient::connectToServer(QString* err) {
  close();
  QString cfgErr;
  if (!imapConfigValid(m_cfg, &cfgErr)) {
    setErrText(err, cfgErr);
    return false;
  }
  m_tlsError.clear();
  const bool plain =
      m_cfg.allowPlainLoopback && imapHostIsLoopback(m_cfg.host);
  m_tls = !plain;
  return plain ? connectPlain(err) : connectTls(err);
}

bool ImapClient::connectTls(QString* err) {
  // Certificate + hostname verification stay ON: no ignoreSslErrors call.
  auto* s = new QSslSocket();
  s->setPeerVerifyMode(QSslSocket::VerifyPeer);
  s->setPeerVerifyName(m_cfg.host.trimmed());
  QObject::connect(s, &QSslSocket::sslErrors, s,
                   [this](const QList<QSslError>& errs) {
                     m_tlsError = errs.isEmpty()
                                      ? m_tlsError
                                      : errs.first().errorString();
                   });
  m_ssl = s;
  m_sock = s;
  s->connectToHostEncrypted(m_cfg.host.trimmed(), quint16(m_cfg.port));
  if (!s->waitForEncrypted(m_cfg.timeoutMs)) {
    const QString detail =
        m_tlsError.isEmpty() ? s->errorString() : m_tlsError;
    close();
    setErrText(err, QStringLiteral("TLS 보안 연결에 실패했습니다(인증서·호스트명 "
                                   "검증). 서버=%1:%2 — %3")
                        .arg(m_cfg.host.trimmed())
                        .arg(m_cfg.port)
                        .arg(detail));
    return false;
  }
  return true;
}

bool ImapClient::connectPlain(QString* err) {
  auto* s = new QTcpSocket();
  m_sock = s;
  s->connectToHost(m_cfg.host.trimmed(), quint16(m_cfg.port));
  if (!s->waitForConnected(m_cfg.timeoutMs)) {
    const QString detail = s->errorString();
    close();
    setErrText(err, QStringLiteral("IMAP 서버(%1:%2)에 연결하지 못했습니다. "
                                   "네트워크·방화벽을 확인하세요. — %3")
                        .arg(m_cfg.host.trimmed())
                        .arg(m_cfg.port)
                        .arg(detail));
    return false;
  }
  return true;
}
