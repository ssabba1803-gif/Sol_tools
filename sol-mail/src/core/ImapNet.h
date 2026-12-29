#pragma once

#include <QByteArray>
#include <QString>

class QSslSocket;

namespace imapnet {

const int kIoTimeoutMs = 8000;

QByteArray quote(const QString& s);
bool responseDone(const QByteArray& buf, const QByteArray& tag);
QByteArray taggedStatus(const QByteArray& buf, const QByteArray& tag);
bool waitConnected(QSslSocket* sock, bool tls, int timeoutMs);
bool waitEncrypted(QSslSocket* sock, int timeoutMs);
bool waitResponse(QSslSocket* sock, const QByteArray& tag, int timeoutMs,
                  QByteArray* out);

}  // namespace imapnet
