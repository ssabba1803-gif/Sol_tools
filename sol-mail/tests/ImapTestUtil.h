#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVector>

#include "FakeImapServer.h"
#include "core/ImapConfig.h"

namespace imaptest {

inline ImapConfig loopCfg(
    quint16 port, const QString& account = QStringLiteral("id@naver.com"),
    const QString& pw = QStringLiteral("app-pass")) {
  ImapConfig c;
  c.host = QStringLiteral("127.0.0.1");
  c.port = port;
  c.account = account;
  c.password = pw;
  c.timeoutMs = 1500;
  c.allowPlainLoopback = true;
  return c;
}

inline QByteArray rawMail(int n) {
  const QByteArray ns = QByteArray::number(n);
  return "From: sender" + ns + " <s" + ns +
         "@naver.com>\r\nTo: id@naver.com\r\nSubject: test mail " + ns +
         "\r\nDate: Mon, 01 Jan 2027 10:00:00 +0900\r\nMessage-ID: <m" + ns +
         "@test>\r\nContent-Type: text/plain; charset=utf-8\r\n\r\nbody " +
         ns + "\r\n";
}

inline FakeImapServer::Folder inboxFolder() {
  FakeImapServer::Folder f;
  f.name = QStringLiteral("INBOX");
  f.uidValidity = 777;
  f.messages.append({10, rawMail(10)});
  f.messages.append({11, rawMail(11)});
  return f;
}

inline bool anyHas(const QStringList& cmds, const QByteArray& needle) {
  for (const QString& line : cmds) {
    if (line.toUtf8().contains(needle)) {
      return true;
    }
  }
  return false;
}

inline bool anyVerb(const QStringList& cmds, const QByteArray& verb,
                    const QByteArray& sub = QByteArray()) {
  for (const QString& line : cmds) {
    const QList<QByteArray> w = line.toUtf8().split(' ');
    if (w.size() < 2 || w.at(1).toUpper() != verb) {
      continue;
    }
    if (sub.isEmpty() || (w.size() >= 3 && w.at(2).toUpper() == sub)) {
      return true;
    }
  }
  return false;
}

inline bool hasAppendLength(const QStringList& cmds, qint64 len) {
  const QByteArray needle = "{" + QByteArray::number(len) + "}";
  for (const QString& line : cmds) {
    const QByteArray b = line.toUtf8();
    if (b.contains(" APPEND ") && b.endsWith(needle)) {
      return true;
    }
  }
  return false;
}

}  // namespace imaptest
