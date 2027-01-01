#include "FakeImapServer.h"

namespace {

QString headerValue(const QByteArray& raw, const QByteArray& field) {
  int end = raw.indexOf("\r\n\r\n");
  if (end < 0) {
    end = raw.indexOf("\n\n");
  }
  const QByteArray head = end < 0 ? raw : raw.left(end);
  const QList<QByteArray> lines = head.split('\n');
  const QByteArray want = field.toLower() + ":";
  for (const QByteArray& rawLine : lines) {
    const QByteArray line = rawLine.trimmed();
    if (!line.toLower().startsWith(want)) {
      continue;
    }
    return QString::fromUtf8(line.mid(want.size())).trimmed();
  }
  return QString();
}

}  // namespace

// UID SEARCH HEADER <field> "<value>": returns UIDs whose header equals the
// requested value (case-insensitive) - enough for the Message-ID existence
// check the restore path uses before APPEND.
QByteArray FakeImapServer::searchHeaderReply(const QByteArray& tag,
                                             const QList<QByteArray>& w,
                                             const QString& selected) {
  Folder* f = findFolder(selected);
  if (!f) {
    return tag + " NO [NONEXISTENT] Unknown mailbox\r\n";
  }
  const QByteArray field = w.at(4);
  const QString want = QString::fromUtf8(w.at(5)).trimmed();
  QByteArray out = "* SEARCH";
  for (const Message& m : f->messages) {
    if (headerValue(m.raw, field).compare(want, Qt::CaseInsensitive) == 0) {
      out += " " + QByteArray::number(m.uid);
    }
  }
  out += "\r\n" + tag + " OK UID SEARCH completed\r\n";
  return out;
}
