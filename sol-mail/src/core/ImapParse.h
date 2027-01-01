#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>
#include <QtGlobal>

struct ImapFolder {
  QString rawName;    // as sent by the server (modified UTF-7)
  QString name;       // decoded for display
  QString flags;      // e.g. "\\HasNoChildren \\Sent"
  QString delimiter;  // "/" or empty for NIL
};

struct ImapFetchMail {
  quint32 uid = 0;
  QByteArray body;
  bool hasBody = false;
};

// Tagged completion status ("A001 OK ...") -> true only for OK.
bool imapReplyOk(const QByteArray& resp, const QByteArray& tag,
                 QString* text);
bool imapParseUidValidity(const QByteArray& resp, qint64* out);
QVector<quint32> imapParseSearch(const QByteArray& resp);
QVector<ImapFolder> imapParseList(const QByteArray& resp);
QVector<ImapFetchMail> imapParseFetch(const QByteArray& resp);
QString imapDecodeUtf7(const QString& raw);
