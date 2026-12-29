#include "core/ImapNet.h"

#include <QAbstractSocket>
#include <QEventLoop>
#include <QSslSocket>
#include <QTimer>

namespace imapnet {

constexpr qsizetype kMaxResponseBytes = 64 * 1024;

QByteArray quote(const QString& s) {
  QString q = s;
  q.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
  q.replace(QLatin1Char('"'), QStringLiteral("\\\""));
  return "\"" + q.toUtf8() + "\"";
}

bool responseDone(const QByteArray& buf, const QByteArray& tag) {
  if (tag.isEmpty()) {
    return buf.contains('\n');
  }
  const QList<QByteArray> lines = buf.split('\n');
  for (const QByteArray& line : lines) {
    const QByteArray t = line.trimmed();
    if (t.startsWith(tag + ' ')) {
      return true;
    }
  }
  return false;
}

QByteArray taggedStatus(const QByteArray& buf, const QByteArray& tag) {
  const QList<QByteArray> lines = buf.split('\n');
  for (const QByteArray& line : lines) {
    const QByteArray t = line.trimmed();
    if (t.startsWith(tag + ' ') && t.size() >= tag.size() + 3) {
      return t.mid(tag.size() + 1, 2).toUpper();
    }
  }
  return QByteArray();
}

bool waitConnected(QSslSocket* sock, bool tls, int timeoutMs) {
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);
  bool ok = false;
  auto done = [&](bool connected) {
    ok = connected;
    loop.quit();
  };
  QObject::connect(sock, &QSslSocket::connected, &loop, [&]() {
    if (!tls) {
      done(true);
    }
  });
  QObject::connect(sock, &QSslSocket::encrypted, &loop, [&]() { done(true); });
  QObject::connect(sock, &QSslSocket::errorOccurred, &loop,
                   [&](QAbstractSocket::SocketError) { done(false); });
  QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
  timer.start(timeoutMs);
  loop.exec();
  return ok;
}

bool waitEncrypted(QSslSocket* sock, int timeoutMs) {
  if (sock->isEncrypted()) {
    return true;
  }
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);
  bool ok = false;
  QObject::connect(sock, &QSslSocket::encrypted, &loop, [&]() {
    ok = true;
    loop.quit();
  });
  QObject::connect(sock, &QSslSocket::errorOccurred, &loop,
                   [&](QAbstractSocket::SocketError) { loop.quit(); });
  QObject::connect(sock, &QSslSocket::disconnected, &loop, &QEventLoop::quit);
  QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
  timer.start(timeoutMs);
  loop.exec();
  return ok && sock->isEncrypted();
}

bool waitResponse(QSslSocket* sock, const QByteArray& tag, int timeoutMs,
                  QByteArray* out) {
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);
  QByteArray buf;
  bool truncated = false;
  auto append = [&](const QByteArray& data) {
    if (buf.size() + data.size() > kMaxResponseBytes) {
      buf.append(data.left(kMaxResponseBytes - buf.size()));
      truncated = true;
      return true;
    }
    buf.append(data);
    return false;
  };
  auto check = [&]() {
    if (append(sock->readAll()) || responseDone(buf, tag)) {
      loop.quit();
    }
  };
  QObject::connect(sock, &QSslSocket::readyRead, &loop, check);
  QObject::connect(sock, &QSslSocket::disconnected, &loop, [&]() {
    append(sock->readAll());
    loop.quit();
  });
  QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
  timer.start(timeoutMs);
  check();
  loop.exec();
  *out = buf;
  if (truncated) {
    return false;
  }
  return responseDone(buf, tag);
}

}  // namespace imapnet
