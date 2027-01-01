#include "core/ImapTokens.h"

namespace {

const int kMaxLiteralTokenBytes = 96 * 1024 * 1024;

bool parseLiteralHeader(const QByteArray& raw, int i, int* len, int* after) {
  int j = i + 1;
  qint64 n = 0;
  bool digits = false;
  while (j < raw.size() && raw.at(j) >= '0' && raw.at(j) <= '9') {
    n = n * 10 + (raw.at(j) - '0');
    digits = true;
    ++j;
    if (n > kMaxLiteralTokenBytes) {
      return false;
    }
  }
  if (!digits) {
    return false;
  }
  if (j < raw.size() && raw.at(j) == '+') {
    ++j;
  }
  if (j + 2 >= raw.size() || raw.at(j) != '}' || raw.at(j + 1) != '\r' ||
      raw.at(j + 2) != '\n') {
    return false;
  }
  *len = int(n);
  *after = j + 3;
  return true;
}

bool isAtomStop(char c) {
  return c == ' ' || c == '\r' || c == '\n' || c == '(' || c == ')' ||
         c == '"';
}

// Parses a quoted string starting at raw[i] == '"'. Escaped characters are
// unescaped; the index after the closing quote is stored in *next.
bool parseQuoted(const QByteArray& raw, int i, QByteArray* val, int* next) {
  val->clear();
  int j = i + 1;
  while (j < raw.size() && raw.at(j) != '"') {
    if (raw.at(j) == '\\' && j + 1 < raw.size()) {
      val->append(raw.at(j + 1));
      j += 2;
      continue;
    }
    val->append(raw.at(j));
    ++j;
  }
  if (j >= raw.size()) {
    return false;
  }
  *next = j + 1;
  return true;
}

}  // namespace

QVector<ImapToken> imapTokenize(const QByteArray& raw) {
  QVector<ImapToken> out;
  int i = 0;
  while (i < raw.size()) {
    const char c = raw.at(i);
    if (c == ' ' || c == '\r' || c == '\n') {
      ++i;
      continue;
    }
    if (c == '(' || c == ')') {
      ImapToken t;
      t.kind = c == '(' ? ImapToken::LParen : ImapToken::RParen;
      out.append(t);
      ++i;
      continue;
    }
    if (c == '"') {
      QByteArray val;
      int next = i + 1;
      const bool closed = parseQuoted(raw, i, &val, &next);
      ImapToken t;
      t.kind = ImapToken::Quoted;
      t.data = val;
      out.append(t);
      i = closed ? next : raw.size();
      continue;
    }
    int len = 0;
    int after = 0;
    const bool literal =
        c == '{' && parseLiteralHeader(raw, i, &len, &after) &&
        after + len <= raw.size();
    if (literal) {
      ImapToken t;
      t.kind = ImapToken::Literal;
      t.data = raw.mid(after, len);
      out.append(t);
      i = after + len;
      continue;
    }
    const int start = i;
    while (i < raw.size() && !isAtomStop(raw.at(i))) {
      ++i;
    }
    if (i == start) {
      ++i;
      continue;
    }
    ImapToken t;
    t.kind = ImapToken::Atom;
    t.data = raw.mid(start, i - start);
    out.append(t);
  }
  return out;
}
