#include "core/ImapCommand.h"

#include <QList>

namespace {

bool isTagChar(uchar c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
         (c >= '0' && c <= '9');
}

// Only the first three tokens matter for the verb test, so a LOGIN line's
// password is never copied into a word list.
QList<QByteArray> leadingWords(const QByteArray& line) {
  QList<QByteArray> out;
  int i = 0;
  while (i < line.size() && out.size() < 3) {
    while (i < line.size() && line.at(i) == ' ') {
      ++i;
    }
    const int start = i;
    while (i < line.size() && line.at(i) != ' ') {
      ++i;
    }
    if (i > start) {
      out.append(line.mid(start, i - start).toUpper());
    }
  }
  return out;
}

QByteArray withTag(const QByteArray& tag, const char* rest) {
  if (tag.isEmpty() || !isTagChar(uchar(tag.at(0)))) {
    return QByteArray();
  }
  for (const char c : tag) {
    if (!isTagChar(uchar(c))) {
      return QByteArray();
    }
  }
  return tag + QByteArrayLiteral(" ") + QByteArray(rest);
}

}  // namespace

bool imapSafeText(const QString& s) {
  return !s.contains(QLatin1Char('\r')) && !s.contains(QLatin1Char('\n')) &&
         !s.contains(QChar(0));
}
QByteArray imapQuote(const QString& s) {
  if (!imapSafeText(s)) {
    return QByteArray();
  }
  QByteArray out;
  out.append('"');
  const QByteArray utf8 = s.toUtf8();
  for (const char c : utf8) {
    if (c == '\\' || c == '"') {
      out.append('\\');
    }
    out.append(c);
  }
  out.append('"');
  return out;
}
QByteArray imapLoginLine(const QByteArray& tag, const QString& user,
                         const QString& pass) {
  if (user.isEmpty() || pass.isEmpty()) {
    return QByteArray();
  }
  const QByteArray qUser = imapQuote(user);
  const QByteArray qPass = imapQuote(pass);
  if (qUser.isEmpty() || qPass.isEmpty()) {
    return QByteArray();
  }
  const QByteArray line = withTag(tag, "LOGIN");
  if (line.isEmpty()) {
    return QByteArray();
  }
  return line + QByteArrayLiteral(" ") + qUser + QByteArrayLiteral(" ") +
         qPass;
}
QByteArray imapListLine(const QByteArray& tag) {
  return withTag(tag, "LIST \"\" \"*\"");
}
QByteArray imapExamineLine(const QByteArray& tag, const QString& mailbox) {
  const QByteArray q = imapQuote(mailbox);
  if (q.isEmpty()) {
    return QByteArray();
  }
  return withTag(tag, "EXAMINE") + QByteArrayLiteral(" ") + q;
}
QByteArray imapUidSearchAllLine(const QByteArray& tag) {
  return withTag(tag, "UID SEARCH ALL");
}
QByteArray imapUidSearchSinceLine(const QByteArray& tag, quint32 firstUid) {
  const QByteArray num = QByteArray::number(qMax<quint32>(1, firstUid));
  return withTag(tag, "UID SEARCH UID") + QByteArrayLiteral(" ") + num +
         QByteArrayLiteral(":*");
}
// Read-only existence check: UID SEARCH HEADER Message-ID "<id>".
QByteArray imapUidSearchMessageIdLine(const QByteArray& tag,
                                      const QString& messageId) {
  const QByteArray q = imapQuote(messageId);
  if (q.isEmpty()) {
    return QByteArray();
  }
  return withTag(tag, "UID SEARCH HEADER Message-ID") +
         QByteArrayLiteral(" ") + q;
}
QByteArray imapUidFetchLine(const QByteArray& tag, quint32 uid) {
  return withTag(tag, "UID FETCH") + QByteArrayLiteral(" ") +
         QByteArray::number(uid) + QByteArrayLiteral(" (UID BODY.PEEK[])");
}
QByteArray imapAppendHead(const QByteArray& tag, const QString& mailbox,
                          qint64 literalBytes) {
  if (literalBytes <= 0) {
    return QByteArray();
  }
  const QByteArray q = imapQuote(mailbox);
  if (q.isEmpty()) {
    return QByteArray();
  }
  return withTag(tag, "APPEND") + QByteArrayLiteral(" ") + q +
         QByteArrayLiteral(" {") + QByteArray::number(literalBytes) +
         QByteArrayLiteral("}");
}
QByteArray imapLogoutLine(const QByteArray& tag) {
  return withTag(tag, "LOGOUT");
}
bool imapCommandAllowed(const QByteArray& line, bool allowAppend) {
  if (line.isEmpty() || line.contains('\r') || line.contains('\n') ||
      line.contains('\0')) {
    return false;
  }
  const QList<QByteArray> w = leadingWords(line);
  if (w.size() < 2) {
    return false;
  }
  const QByteArray& verb = w.at(1);
  if (verb == "UID") {
    return w.size() >= 3 &&
           (w.at(2) == "SEARCH" || w.at(2) == "FETCH");
  }
  if (verb == "LOGIN" || verb == "LIST" || verb == "EXAMINE" ||
      verb == "LOGOUT" || verb == "NOOP") {
    return true;
  }
  return allowAppend && verb == "APPEND";
}
