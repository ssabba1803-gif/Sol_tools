#include "FakeImapServer.h"

#include <QAbstractSocket>
#include <QTcpSocket>

bool FakeImapServer::readMore(QTcpSocket* sock, QByteArray* buf) {
  if (m_stop) {
    return false;
  }
  if (sock->bytesAvailable() <= 0) {
    sock->waitForReadyRead(100);
  }
  buf->append(sock->readAll());
  return sock->state() == QAbstractSocket::ConnectedState;
}

void FakeImapServer::handle(QTcpSocket* sock) {
  QByteArray buf;
  QString selected;
  while (!m_stop) {
    const int idx = buf.indexOf("\r\n");
    if (idx < 0 && !readMore(sock, &buf)) {
      return;
    }
    if (idx < 0) {
      continue;
    }
    const QByteArray line = buf.left(idx);
    buf.remove(0, idx + 2);
    QByteArray out;
    bool closeConn = false;
    handleLine(sock, &buf, line, &selected, &out, &closeConn);
    if (!out.isEmpty()) {
      sock->write(out);
      sock->waitForBytesWritten(2000);
    }
    if (closeConn) {
      return;
    }
  }
}

void FakeImapServer::recordCommand(const QByteArray& line) {
  std::lock_guard<std::mutex> lock(m_mutex);
  m_commands.append(QString::fromUtf8(line));
}

void FakeImapServer::addAppended(const QByteArray& payload) {
  std::lock_guard<std::mutex> lock(m_mutex);
  m_appended.append(payload);
}

void FakeImapServer::addMessage(const QString& folder, quint32 uid,
                                const QByteArray& raw) {
  std::lock_guard<std::mutex> lock(m_mutex);
  for (Folder& f : m_folders) {
    if (f.name.compare(folder, Qt::CaseInsensitive) == 0) {
      Message m;
      m.uid = uid;
      m.raw = raw;
      f.messages.append(m);
      return;
    }
  }
}

QStringList FakeImapServer::commands() const {
  std::lock_guard<std::mutex> lock(m_mutex);
  return m_commands;
}

QVector<QByteArray> FakeImapServer::appended() const {
  std::lock_guard<std::mutex> lock(m_mutex);
  return m_appended;
}

FakeImapServer::Folder* FakeImapServer::findFolder(const QString& name) {
  for (Folder& f : m_folders) {
    if (f.name.compare(name, Qt::CaseInsensitive) == 0) {
      return &f;
    }
  }
  return nullptr;
}

bool FakeImapServer::appendLiteral(QTcpSocket* sock, QByteArray* buf,
                                   int len, QByteArray* payload) {
  while (buf->size() < len + 2) {
    if (!readMore(sock, buf)) {
      return false;
    }
  }
  *payload = buf->left(len);
  buf->remove(0, len + 2);
  return true;
}
