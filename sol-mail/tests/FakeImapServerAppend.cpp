#include "FakeImapServer.h"

#include <QTcpSocket>

QByteArray FakeImapServer::appendReply(QTcpSocket* sock, QByteArray* buf,
                                       const QByteArray& tag,
                                       const QList<QByteArray>& w) {
  if (w.size() < 3) {
    return tag + " BAD missing mailbox\r\n";
  }
  const QByteArray last = w.last();
  bool ok = false;
  const int len = last.mid(1, last.size() - 2).toInt(&ok);
  if (!last.startsWith('{') || !last.endsWith('}') || !ok) {
    return tag + " BAD expected literal\r\n";
  }
  QByteArray payload;
  if (m_untaggedBeforeCont) {
    sock->write("* 3 EXISTS\r\n");
  }
  sock->write("+ Ready for literal data\r\n");
  sock->waitForBytesWritten(2000);
  if (!appendLiteral(sock, buf, len, &payload)) {
    return QByteArray();
  }
  Folder* f = findFolder(QString::fromUtf8(w.at(2)));
  if (!f) {
    return tag + " NO [TRYCREATE] Unknown mailbox\r\n";
  }
  if (!m_failAppendToken.isEmpty() && payload.contains(m_failAppendToken)) {
    return tag + " NO [OVERQUOTA] append rejected\r\n";
  }
  quint32 next = 1;
  for (const Message& m : f->messages) {
    next = qMax(next, m.uid + 1);
  }
  Message added;
  added.uid = next;
  added.raw = payload;
  f->messages.append(added);
  addAppended(payload);
  return tag + " OK APPEND completed\r\n";
}
