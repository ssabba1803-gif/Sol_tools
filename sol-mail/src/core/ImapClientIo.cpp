#include "core/ImapClient.h"

#include <QAbstractSocket>
#include <QTcpSocket>

#include "core/ErrorUtil.h"

namespace {
const int kMaxLineBytes = 1024 * 1024;
}  // namespace

bool ImapClient::writeAll(const QByteArray& bytes, QString* err) {
  if (!m_sock) {
    fail(err, QStringLiteral("IMAP 서버에 연결되어 있지 않습니다."));
    return false;
  }
  qint64 off = 0;
  while (off < bytes.size()) {
    const qint64 n =
        m_sock->write(bytes.constData() + off, bytes.size() - off);
    if (n <= 0) {
      fail(err, QStringLiteral("IMAP 서버로 데이터를 보내지 못했습니다: %1")
                    .arg(m_sock->errorString()));
      return false;
    }
    off += n;
    while (m_sock->bytesToWrite() > 0) {
      const bool flushed = m_sock->waitForBytesWritten(m_cfg.timeoutMs);
      if (!flushed && m_sock->bytesToWrite() > 0) {
        fail(err, QStringLiteral("IMAP 서버로 보내는 시간이 초과되었습니다."));
        return false;
      }
    }
  }
  return true;
}

bool ImapClient::fillMore(QString* err) {
  for (;;) {
    if (!m_sock) {
      fail(err, QStringLiteral("IMAP 서버에 연결되어 있지 않습니다."));
      return false;
    }
    if (m_sock->bytesAvailable() > 0) {
      m_rx.append(m_sock->readAll());
      return true;
    }
    if (m_sock->state() != QAbstractSocket::ConnectedState) {
      fail(err, QStringLiteral("IMAP 서버 연결이 끊어졌습니다."));
      return false;
    }
    const bool ready = m_sock->waitForReadyRead(m_cfg.timeoutMs);
    if (ready) {
      continue;
    }
    if (m_sock->bytesAvailable() > 0) {
      m_rx.append(m_sock->readAll());
      return true;
    }
    const bool closed =
        m_sock->state() != QAbstractSocket::ConnectedState;
    fail(err, closed ? QStringLiteral("IMAP 서버 연결이 끊어졌습니다.")
                     : QStringLiteral("IMAP 서버 응답을 기다리다 시간이 "
                                      "초과되었습니다."));
    return false;
  }
}

bool ImapClient::takeLine(QByteArray* out, QString* err) {
  for (;;) {
    const int idx = m_rx.indexOf("\r\n");
    if (idx >= 0) {
      *out = m_rx.left(idx + 2);
      m_rx.remove(0, idx + 2);
      return true;
    }
    if (m_rx.size() > kMaxLineBytes) {
      fail(err, QStringLiteral("IMAP 응답 한 줄이 너무 깁니다."));
      return false;
    }
    if (!fillMore(err)) {
      return false;
    }
  }
}
