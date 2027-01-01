#include "FakeImapServer.h"

#include <QTcpSocket>

namespace {

QByteArray parseQuotedWord(const QByteArray& line, int* pos) {
  int i = *pos + 1;
  QByteArray w;
  while (i < line.size() && line.at(i) != '"') {
    if (line.at(i) == '\\' && i + 1 < line.size()) {
      w.append(line.at(i + 1));
      i += 2;
      continue;
    }
    w.append(line.at(i));
    ++i;
  }
  if (i < line.size()) {
    ++i;
  }
  *pos = i;
  return w;
}

QByteArray parseWord(const QByteArray& line, int* pos) {
  int i = *pos;
  while (i < line.size() && line.at(i) == ' ') {
    ++i;
  }
  if (i >= line.size()) {
    *pos = i;
    return QByteArray();
  }
  if (line.at(i) == '"') {
    const QByteArray w = parseQuotedWord(line, &i);
    *pos = i;
    return w;
  }
  QByteArray w;
  while (i < line.size() && line.at(i) != ' ') {
    w.append(line.at(i));
    ++i;
  }
  *pos = i;
  return w;
}

}  // namespace

QList<QByteArray> fakeImapSplitWords(const QByteArray& line) {
  QList<QByteArray> out;
  int pos = 0;
  while (pos < line.size()) {
    const QByteArray w = parseWord(line, &pos);
    if (w.isEmpty()) {
      break;
    }
    out.append(w);
  }
  return out;
}

QByteArray FakeImapServer::loginReply(const QByteArray& tag,
                                      const QList<QByteArray>& w) {
  const bool ok = !m_failLogin && w.size() >= 4 &&
                  QString::fromUtf8(w.at(2)) == m_user &&
                  QString::fromUtf8(w.at(3)) == m_pass;
  if (ok) {
    return tag + " OK LOGIN completed\r\n";
  }
  QByteArray text = "invalid credentials";
  if (m_echoPass && w.size() >= 4) {
    text += " pw=" + w.at(3);
  }
  return tag + " NO [AUTHENTICATIONFAILED] " + text + "\r\n";
}

QByteArray FakeImapServer::listReply(const QByteArray& tag) {
  QByteArray out;
  for (const Folder& f : m_folders) {
    out += "* LIST (" + f.flags.toUtf8() + ") \"/\" \"" +
           f.name.toUtf8() + "\"\r\n";
  }
  out += tag + " OK LIST completed\r\n";
  return out;
}

QByteArray FakeImapServer::examineReply(const QByteArray& tag,
                                        const QList<QByteArray>& w,
                                        QString* selected) {
  if (w.size() < 3) {
    return tag + " BAD missing mailbox\r\n";
  }
  Folder* f = findFolder(QString::fromUtf8(w.at(2)));
  if (!f) {
    return tag + " NO [NONEXISTENT] Unknown mailbox\r\n";
  }
  if (f->examineFails) {
    return tag + " NO [CANNOT] cannot open this mailbox\r\n";
  }
  *selected = f->name;
  quint32 next = 1;
  for (const Message& m : f->messages) {
    next = qMax(next, m.uid + 1);
  }
  QByteArray out = "* " + QByteArray::number(f->messages.size()) +
                   " EXISTS\r\n* 0 RECENT\r\n";
  out += "* FLAGS (\\Answered \\Flagged \\Deleted \\Seen \\Draft)\r\n";
  out += "* OK [UIDVALIDITY " + QByteArray::number(f->uidValidity) +
         "] UIDs valid\r\n";
  out += "* OK [UIDNEXT " + QByteArray::number(next) +
         "] Predicted next UID\r\n";
  out += tag + " OK [READ-ONLY] EXAMINE completed\r\n";
  return out;
}
