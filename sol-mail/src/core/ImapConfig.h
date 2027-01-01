#pragma once

#include <QString>
#include <QtGlobal>

// Naver IMAP presets. The password is never stored in settings.ini: it is
// kept only in SecretStore (DPAPI on Windows) and passed in transiently.
struct ImapConfig {
  QString host = QStringLiteral("imap.naver.com");
  int port = 993;
  QString account;   // id@naver.com
  QString password;  // transient value loaded from SecretStore
  int recentCount = 100;
  int timeoutMs = 10000;
  // Test-only plaintext transport, honoured only for loopback hosts.
  bool allowPlainLoopback = false;
};

bool imapHostIsLoopback(const QString& host);
bool imapConfigValid(const ImapConfig& c, QString* err);
QString imapPasswordKey(const QString& host, const QString& account);
QString imapSourceKey(const QString& host, const QString& account,
                      const QString& mailbox, qint64 uidValidity,
                      quint32 uid);
QString imapAccountNorm(const QString& account);
