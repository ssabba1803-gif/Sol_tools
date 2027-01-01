#include "FakeImapServer.h"

#include <QTcpSocket>

QList<QByteArray> fakeImapSplitWords(const QByteArray& line);

QByteArray FakeImapServer::searchReply(const QByteArray& tag,
                                       const QList<QByteArray>& w,
                                       const QString& selected) {
  Folder* f = findFolder(selected);
  if (!f) {
    return tag + " NO [NONEXISTENT] Unknown mailbox\r\n";
  }
  const bool all = w.size() >= 4 && w.at(3).toUpper() == "ALL";
  quint32 minUid = 0;
  if (w.size() >= 5 && w.at(3).toUpper() == "UID") {
    const QByteArray range = w.at(4);
    minUid = range.left(range.indexOf(':')).toUInt();
  }
  QByteArray out = "* SEARCH";
  for (const Message& m : f->messages) {
    if (!all && m.uid < minUid) {
      continue;
    }
    out += " " + QByteArray::number(m.uid);
  }
  out += "\r\n" + tag + " OK UID SEARCH completed\r\n";
  return out;
}

QByteArray FakeImapServer::fetchReply(const QByteArray& tag,
                                      const QList<QByteArray>& w,
                                      const QString& selected) {
  Folder* f = findFolder(selected);
  if (!f) {
    return tag + " NO [NONEXISTENT] Unknown mailbox\r\n";
  }
  if (w.size() < 4) {
    return tag + " BAD missing uid\r\n";
  }
  const quint32 uid = w.at(3).toUInt();
  for (int i = 0; i < f->messages.size(); ++i) {
    const Message& m = f->messages.at(i);
    if (m.uid != uid) {
      continue;
    }
    QByteArray out = "* " + QByteArray::number(i + 1) + " FETCH (UID " +
                     QByteArray::number(m.uid) + " BODY[] {" +
                     QByteArray::number(m.raw.size()) + "}\r\n";
    out += m.raw;
    out += ")\r\n" + tag + " OK UID FETCH completed\r\n";
    return out;
  }
  return tag + " OK UID FETCH completed\r\n";
}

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

void FakeImapServer::handleLine(QTcpSocket* sock, QByteArray* buf,
                                const QByteArray& line, QString* selected,
                                QByteArray* out, bool* closeConn) {
  recordCommand(line);
  const QList<QByteArray> w = fakeImapSplitWords(line);
  if (w.size() < 2) {
    *out = "* BAD missing tag\r\n";
    return;
  }
  const QByteArray tag = w.at(0);
  const QByteArray verb = w.at(1).toUpper();
  if (verb == "CAPABILITY") {
    *out = "* CAPABILITY IMAP4rev1\r\n" + tag +
           " OK CAPABILITY completed\r\n";
    return;
  }
  if (verb == "NOOP") {
    *out = tag + " OK NOOP completed\r\n";
    return;
  }
  if (verb == "LOGOUT") {
    *out = "* BYE fake closing\r\n" + tag + " OK LOGOUT completed\r\n";
    *closeConn = true;
    return;
  }
  if (verb == "LOGIN") {
    *out = loginReply(tag, w);
    return;
  }
  if (verb == "LIST") {
    *out = listReply(tag);
    return;
  }
  if (verb == "EXAMINE" || verb == "SELECT") {
    *out = examineReply(tag, w, selected);
    return;
  }
  const bool isUid = verb == "UID" && w.size() >= 3;
  if (isUid && w.at(2).toUpper() == "SEARCH") {
    *out = searchReply(tag, w, *selected);
    return;
  }
  if (isUid && w.at(2).toUpper() == "FETCH") {
    *out = fetchReply(tag, w, *selected);
    return;
  }
  if (verb == "APPEND") {
    *out = appendReply(sock, buf, tag, w);
    return;
  }
  *out = tag + " BAD unknown command\r\n";
}
