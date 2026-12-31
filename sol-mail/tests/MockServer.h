#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <functional>


struct MockRequest {
  QString method;
  QString path;
  QByteArray headers;
  QByteArray body;
};

inline QByteArray okHeader(const QByteArray& contentType) {
  return "HTTP/1.1 200 OK\r\nContent-Type: " + contentType +
         "\r\nConnection: close\r\n\r\n";
}

inline QByteArray errorResponse(int code, const QByteArray& body) {
  return "HTTP/1.1 " + QByteArray::number(code) + " Error\r\n"
         "Content-Type: application/json\r\nConnection: close\r\n"
         "Content-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" +
         body;
}

inline QByteArray sseEvent(const QString& text) {
  QJsonObject delta;
  delta.insert(QStringLiteral("content"), text);
  QJsonObject choice;
  choice.insert(QStringLiteral("delta"), delta);
  QJsonArray choices;
  choices.append(choice);
  QJsonObject root;
  root.insert(QStringLiteral("choices"), choices);
  return "data: " +
         QJsonDocument(root).toJson(QJsonDocument::Compact) + "\n\n";
}

// Streams pieces with a fixed gap, then [DONE] and closes the socket.
inline void streamPieces(QTcpSocket* sock, const QStringList& pieces,
                         int gapMs) {
  sock->write(okHeader("text/event-stream"));
  int i = 0;
  for (const QString& p : pieces) {
    const int delay = gapMs * (++i);
    QTimer::singleShot(delay, sock, [sock, p]() {
      if (sock->state() == QAbstractSocket::ConnectedState) {
        sock->write(sseEvent(p));
        sock->flush();
      }
    });
  }
  QTimer::singleShot(gapMs * (i + 1), sock, [sock]() {
    if (sock->state() == QAbstractSocket::ConnectedState) {
      sock->write("data: [DONE]\n\n");
      sock->flush();
      sock->disconnectFromHost();
    }
  });
}

class MockServer : public QObject {
  Q_OBJECT
 public:
  using Handler = std::function<void(QTcpSocket*, const MockRequest&)>;
  explicit MockServer(QObject* parent = nullptr) : QObject(parent) {
    connect(&m_server, &QTcpServer::newConnection, this,
            [this]() { onConn(); });
  }
  bool start() { return m_server.listen(QHostAddress::LocalHost, 0); }
  QString baseUrl() const {
    return QStringLiteral("http://127.0.0.1:%1/v1")
        .arg(m_server.serverPort());
  }
  void setHandler(Handler h) { m_handler = std::move(h); }
  QVector<MockRequest> requests;

 private:
  void onConn() {
    while (QTcpSocket* s = m_server.nextPendingConnection()) {
      s->setParent(this);
      connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
      connect(s, &QTcpSocket::readyRead, this, [this, s]() { onRead(s); });
    }
  }
  void onRead(QTcpSocket* s) {
    QByteArray& buf = m_bufs[s];
    buf.append(s->readAll());
    const int hdrEnd = int(buf.indexOf("\r\n\r\n"));
    if (hdrEnd < 0) {
      return;
    }
    const QByteArray head = buf.left(hdrEnd);
    int contentLen = 0;
    for (const QByteArray& line : head.split('\n')) {
      if (line.toLower().startsWith("content-length:")) {
        contentLen = line.mid(15).trimmed().toInt();
      }
    }
    if (buf.size() < hdrEnd + 4 + contentLen) {
      return;
    }
    const QByteArray body = buf.mid(hdrEnd + 4, contentLen);
    m_bufs.remove(s);
    const QList<QByteArray> firstLine = head.split('\n').first().split(' ');
    MockRequest req;
    req.method = firstLine.value(0);
    req.path = firstLine.value(1);
    req.headers = head;
    req.body = body;
    requests.append(req);
    if (m_handler) {
      m_handler(s, req);
    }
  }
  QTcpServer m_server;
  Handler m_handler;
  QHash<QTcpSocket*, QByteArray> m_bufs;
};
