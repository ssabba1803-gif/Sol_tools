#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

#include "core/ImapConfig.h"
#include "core/ImapParse.h"

class QTcpSocket;
class QSslSocket;

// Minimal IMAP client for Naver Mail. Read-only by default: EXAMINE (never
// SELECT) and BODY.PEEK[] (never changes the server \Seen flag). APPEND is
// allowed only when constructed with allowAppend=true (restore path);
// STORE/EXPUNGE/DELETE/COPY/SELECT are never allowed.
class ImapClient {
 public:
  ImapClient(const ImapConfig& cfg, bool allowAppend = false);
  ~ImapClient();
  bool connectToServer(QString* err);
  bool login(QString* err);
  bool list(QVector<ImapFolder>* out, QString* err);
  bool examine(const QString& mailbox, qint64* uidValidity, QString* err);
  bool uidSearchAll(QVector<quint32>* out, QString* err);
  bool uidSearchSince(quint32 lastUid, QVector<quint32>* out, QString* err);
  bool uidSearchMessageId(const QString& messageId, QVector<quint32>* out,
                          QString* err);
  bool uidFetch(quint32 uid, QByteArray* raw, QString* err);
  bool appendMessage(const QString& mailbox, const QByteArray& message,
                     QString* err);
  void logout();
  void close();
  bool isConnected() const;
  QString lastError() const { return m_err; }

 private:
  bool connectTls(QString* err);
  bool connectPlain(QString* err);
  bool sendLine(const QByteArray& line, QByteArray* resp, QString* err);
  bool sendLiteral(const QByteArray& head, const QByteArray& literal,
                   QByteArray* resp, QString* err);
  bool sendAfterContinuation(const QByteArray& tag,
                             const QByteArray& literal, QByteArray* resp,
                             QString* err);
  bool writeAll(const QByteArray& bytes, QString* err);
  bool readReply(const QByteArray& tag, QByteArray* resp, QString* err);
  bool readReplyInto(const QByteArray& tag, QByteArray* resp,
                     QString* err);
  bool readLogicalLine(QByteArray* out, QString* err);
  bool takeLine(QByteArray* out, QString* err);
  bool fillMore(QString* err);
  bool finish(const QByteArray& tag, const QByteArray& resp,
              const QString& context, QString* err) const;
  QByteArray nextTag();
  QString redact(const QString& text) const;
  void fail(QString* err, const QString& msg);

  ImapConfig m_cfg;
  bool m_allowAppend = false;
  bool m_tls = true;
  bool m_broken = false;
  QTcpSocket* m_sock = nullptr;
  QSslSocket* m_ssl = nullptr;
  QByteArray m_rx;
  int m_tagSeq = 0;
  QString m_tlsError;
  QString m_err;
};
