#pragma once

#include <QByteArray>
#include <QVector>

// One token of an IMAP response. Literals ({n}CRLF + n bytes) are decoded as
// raw bytes so binary mail bodies never get split on CRLF inside them.
struct ImapToken {
  enum Kind { Atom, Quoted, Literal, LParen, RParen };
  Kind kind = Atom;
  QByteArray data;
};

QVector<ImapToken> imapTokenize(const QByteArray& raw);
