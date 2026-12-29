#pragma once

#include <QByteArray>
#include <QObject>
#include <QSet>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>

// Minimal IMAP4rev1 test double: greets, answers LOGIN with OK/NO and counts
// every connection and LOGIN attempt so single-attempt lockout can be checked.
class MockImapServer : public QObject {
  Q_OBJECT
 public:
  explicit MockImapServer(QObject* parent = nullptr) : QObject(parent) {
    connect(&m_server, &QTcpServer::newConnection, this, [this]() {
      while (QTcpSocket* s = m_server.nextPendingConnection()) {
        s->setParent(this);
        ++connections;
        s->write("* OK [CAPABILITY IMAP4rev1] Mock IMAP ready\r\n");
        s->flush();
        connect(s, &QTcpSocket::readyRead, this, [this, s]() { onRead(s); });
        connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
      }
    });
  }
  bool start() { return m_server.listen(QHostAddress::LocalHost, 0); }
  int port() const { return m_server.serverPort(); }
  QString password = QStringLiteral("correct-pass");
  QString user = QStringLiteral("user@corp.com");
  int connections = 0;
  int loginAttempts = 0;
  int startTlsAttempts = 0;
  int tlsMode = 0;  // 0 = reject STARTTLS, 1 = accept then drop TLS
  bool plaintextAfterTls = false;
  bool untaggedAuthFail = false;

 private:
  void onRead(QTcpSocket* s) {
    const QByteArray incoming = s->readAll();
    handleIncoming(s, incoming);
  }
  void handleIncoming(QTcpSocket* s, const QByteArray& incoming) {
    if (m_expectTls.contains(s)) {
      plaintextAfterTls =
          plaintextAfterTls || incoming.contains("LOGIN");
      s->disconnectFromHost();
      return;
    }
    QByteArray& buf = m_bufs[s];
    buf.append(incoming);
    while (true) {
      const int nl = int(buf.indexOf('\n'));
      if (nl < 0) {
        return;
      }
      const QByteArray line = buf.left(nl).trimmed();
      buf.remove(0, nl + 1);
      handleLine(s, line);
    }
  }
  void replyStartTls(QTcpSocket* s) {
    ++startTlsAttempts;
    if (tlsMode == 1) {
      m_expectTls.insert(s);
      s->write("a0 OK Begin TLS negotiation now\r\n");
    } else {
      s->write("a0 NO STARTTLS not supported\r\n");
    }
    s->flush();
  }
  void replyLogin(QTcpSocket* s, bool ok) {
    if (!ok && untaggedAuthFail) {
      s->write("* NO [AUTHENTICATIONFAILED] invalid credentials\r\n");
      s->flush();
      s->disconnectFromHost();
      return;
    }
    s->write(ok ? "a1 OK LOGIN completed\r\n"
                : "a1 NO [AUTHENTICATIONFAILED] invalid credentials\r\n");
    s->flush();
  }
  void handleLine(QTcpSocket* s, const QByteArray& line) {
    if (line.startsWith("a0 STARTTLS")) {
      replyStartTls(s);
      return;
    }
    if (line.startsWith("a2 LOGOUT")) {
      s->write("* BYE Logging out\r\na2 OK LOGOUT completed\r\n");
      s->flush();
      s->disconnectFromHost();
      return;
    }
    if (!line.startsWith("a1 LOGIN ")) {
      return;
    }
    ++loginAttempts;
    const QByteArray expected =
        "a1 LOGIN \"" + user.toUtf8() + "\" \"" + password.toUtf8() + "\"";
    replyLogin(s, line == expected);
  }
  QTcpServer m_server;
  QHash<QTcpSocket*, QByteArray> m_bufs;
  QSet<QTcpSocket*> m_expectTls;
};
