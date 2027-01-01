#include "core/ImapParse.h"

#include "core/ImapTokens.h"

namespace {

bool isAtom(const ImapToken& t, const char* upper) {
  return t.kind == ImapToken::Atom &&
         t.data.toUpper() == QByteArray(upper);
}

bool isUint(const ImapToken& t) {
  if (t.kind != ImapToken::Atom || t.data.isEmpty()) {
    return false;
  }
  for (const char c : t.data) {
    if (c < '0' || c > '9') {
      return false;
    }
  }
  return true;
}

}  // namespace

QVector<ImapFetchMail> imapParseFetch(const QByteArray& resp) {
  QVector<ImapFetchMail> out;
  const QVector<ImapToken> toks = imapTokenize(resp);
  int i = 0;
  while (i + 4 < toks.size()) {
    const bool head = isAtom(toks.at(i), "*") && isUint(toks.at(i + 1)) &&
                      isAtom(toks.at(i + 2), "FETCH") &&
                      toks.at(i + 3).kind == ImapToken::LParen;
    if (!head) {
      ++i;
      continue;
    }
    ImapFetchMail m;
    int depth = 1;
    int j = i + 4;
    while (j < toks.size() && depth > 0) {
      const ImapToken& t = toks.at(j);
      if (t.kind == ImapToken::LParen) {
        ++depth;
        ++j;
        continue;
      }
      if (t.kind == ImapToken::RParen) {
        --depth;
        ++j;
        continue;
      }
      if (isAtom(t, "UID") && j + 1 < toks.size() &&
          isUint(toks.at(j + 1))) {
        m.uid = toks.at(j + 1).data.toUInt();
        j += 2;
        continue;
      }
      const bool body = t.kind == ImapToken::Atom &&
                        t.data.toUpper().startsWith("BODY[") &&
                        j + 1 < toks.size() &&
                        toks.at(j + 1).kind == ImapToken::Literal;
      if (body) {
        m.body = toks.at(j + 1).data;
        m.hasBody = true;
        j += 2;
        continue;
      }
      ++j;
    }
    out.append(m);
    i = j;
  }
  return out;
}
