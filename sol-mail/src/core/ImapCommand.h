#pragma once

#include <QByteArray>
#include <QString>
#include <QtGlobal>

// Read-only command whitelist for the Naver IMAP client. Values that would
// let a caller inject a second command (CR, LF, NUL) are rejected before a
// command line is ever built.
bool imapSafeText(const QString& s);
QByteArray imapQuote(const QString& s);  // empty when s is unsafe

QByteArray imapLoginLine(const QByteArray& tag, const QString& user,
                         const QString& pass);
QByteArray imapListLine(const QByteArray& tag);
QByteArray imapExamineLine(const QByteArray& tag, const QString& mailbox);
QByteArray imapUidSearchAllLine(const QByteArray& tag);
QByteArray imapUidSearchSinceLine(const QByteArray& tag, quint32 firstUid);
QByteArray imapUidSearchMessageIdLine(const QByteArray& tag,
                                      const QString& messageId);
QByteArray imapUidFetchLine(const QByteArray& tag, quint32 uid);
QByteArray imapAppendHead(const QByteArray& tag, const QString& mailbox,
                          qint64 literalBytes);
QByteArray imapLogoutLine(const QByteArray& tag);

// Allowed verbs: LOGIN, LIST, EXAMINE, UID SEARCH (ALL / UID / HEADER
// Message-ID), UID FETCH, LOGOUT, NOOP and (only when allowAppend) APPEND.
// STORE/EXPUNGE/DELETE/SELECT/COPY are always rejected.
bool imapCommandAllowed(const QByteArray& line, bool allowAppend);
