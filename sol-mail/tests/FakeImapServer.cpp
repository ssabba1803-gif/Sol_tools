#include "FakeImapServer.h"

#include <QHostAddress>
#include <QMutexLocker>
#include <QTcpServer>
#include <QTcpSocket>

namespace {

void setErr(QString* err, const QString& msg) {
  if (err) {
    *err = msg;
  }
}

}  // namespace

FakeImapServer::FakeImapServer(const QVector<Folder>& folders)
    : m_folders(folders) {}

FakeImapServer::~FakeImapServer() {
  stop();
}

void FakeImapServer::setAuth(const QString& user, const QString& pass) {
  m_user = user;
  m_pass = pass;
}

void FakeImapServer::setFailLogin(bool fail, bool echoPassword) {
  m_failLogin = fail;
  m_echoPass = echoPassword;
}

void FakeImapServer::setFailAppendToken(const QByteArray& token) {
  m_failAppendToken = token;
}

void FakeImapServer::setFailFetchUid(quint32 uid) {
  m_failFetchUid = uid;
}

void FakeImapServer::setUntaggedBeforeContinuation(bool on) {
  m_untaggedBeforeCont = on;
}

bool FakeImapServer::start(QString* err) {
  m_stop = false;
  m_ready = false;
  m_thread = std::thread([this]() { run(); });
  std::unique_lock<std::mutex> lk(m_mutex);
  m_cv.wait(lk, [this]() { return m_ready; });
  if (m_port == 0) {
    setErr(err, m_startErr);
    return false;
  }
  return true;
}

void FakeImapServer::stop() {
  m_stop = true;
  if (m_thread.joinable()) {
    m_thread.join();
  }
}

void FakeImapServer::run() {
  QTcpServer server;
  const bool ok = server.listen(QHostAddress::LocalHost, 0);
  {
    std::lock_guard<std::mutex> lk(m_mutex);
    m_port = ok ? server.serverPort() : 0;
    m_startErr = ok ? QString() : server.errorString();
    m_ready = true;
  }
  m_cv.notify_all();
  if (!ok) {
    return;
  }
  while (!m_stop) {
    if (!server.waitForNewConnection(100)) {
      continue;
    }
    QTcpSocket* sock = server.nextPendingConnection();
    handle(sock);
    sock->disconnectFromHost();
    sock->close();
    delete sock;
  }
  server.close();
}
