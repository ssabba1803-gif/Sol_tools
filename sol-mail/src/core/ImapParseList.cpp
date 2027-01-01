#include "core/ImapParse.h"

#include <QStringList>

#include "core/ImapTokens.h"

namespace {

bool isAtom(const ImapToken& t, const char* upper) {
  return t.kind == ImapToken::Atom &&
         t.data.toUpper() == QByteArray(upper);
}

bool isText(const ImapToken& t) {
  return t.kind == ImapToken::Atom || t.kind == ImapToken::Quoted ||
         t.kind == ImapToken::Literal;
}

}  // namespace

QVector<ImapFolder> imapParseList(const QByteArray& resp) {
  QVector<ImapFolder> out;
  const QVector<ImapToken> toks = imapTokenize(resp);
  int i = 0;
  while (i + 3 < toks.size()) {
    if (!isAtom(toks.at(i), "*") || !isAtom(toks.at(i + 1), "LIST")) {
      ++i;
      continue;
    }
    int j = i + 2;
    if (toks.at(j).kind != ImapToken::LParen) {
      ++i;
      continue;
    }
    ++j;
    QStringList flags;
    while (j < toks.size() && toks.at(j).kind != ImapToken::RParen) {
      if (isText(toks.at(j))) {
        flags.append(QString::fromUtf8(toks.at(j).data));
      }
      ++j;
    }
    ++j;  // RParen
    if (j + 1 >= toks.size()) {
      break;
    }
    ImapFolder f;
    const ImapToken& delim = toks.at(j);
    if (isText(delim) && delim.data.compare("NIL", Qt::CaseInsensitive) != 0) {
      f.delimiter = QString::fromUtf8(delim.data);
    }
    const ImapToken& nameTok = toks.at(j + 1);
    if (!isText(nameTok)) {
      i = j + 2;
      continue;
    }
    f.rawName = QString::fromUtf8(nameTok.data);
    f.name = imapDecodeUtf7(f.rawName);
    f.flags = flags.join(QLatin1Char(' '));
    out.append(f);
    i = j + 2;
  }
  return out;
}
