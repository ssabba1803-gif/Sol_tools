#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSettings>
#include <QTemporaryDir>

#include "Check.h"
#include "MockImapServer.h"
#include "core/AppPaths.h"
#include "core/CredentialStore.h"
#include "core/ImapSource.h"

int runImapSecurityTests() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  apppaths::setDataDirOverride(tmp.path());
  MockImapServer server;
  CHECK(server.start());
  MemoryCredentialStore creds;
  const QString host = QStringLiteral("127.0.0.1");
  QString err;
  ImapSource a(host, server.port(), QStringLiteral("none"), server.user,
               &creds);
  CHECK(a.setPassword(QStringLiteral("wrong"), &err));
  CHECK(!a.testConnection(&err));
  CHECK(a.isLocked());
  const int conns = server.connections;
  const int logins = server.loginAttempts;
  CHECK(QSettings(apppaths::settingsPath(), QSettings::IniFormat)
            .contains(imapLockKey(host, server.user)));

  // Object recreated in the same process: lock persists, zero retries.
  ImapSource b(host, server.port(), QStringLiteral("none"), server.user,
               &creds);
  CHECK(b.isLocked());
  CHECK(imapLockedPersisted(host, server.user));
  CHECK(!b.testConnection(&err));
  CHECK(err.contains(QStringLiteral("잠금")));
  CHECK(b.authAttemptCount() == 0);
  CHECK(server.connections == conns && server.loginAttempts == logins);

  // Simulated restart: fresh credential store (DPAPI equivalent) still
  // honors the persisted lock from settings.ini without any network try.
  MemoryCredentialStore creds2;
  CHECK(creds2.store(imapCredentialKey(host, server.user),
                     QStringLiteral("wrong"), &err));
  ImapSource c(host, server.port(), QStringLiteral("none"), server.user,
               &creds2);
  CHECK(c.isLocked());
  CHECK(!c.testConnection(&err));
  CHECK(c.authAttemptCount() == 0);
  CHECK(server.connections == conns && server.loginAttempts == logins);

  // Only setPassword unlocks and clears the persisted flag.
  server.password = QStringLiteral("good");
  CHECK(b.setPassword(QStringLiteral("good"), &err));
  CHECK(!b.isLocked());
  CHECK(!imapLockedPersisted(host, server.user));
  CHECK(!QSettings(apppaths::settingsPath(), QSettings::IniFormat)
             .contains(imapLockKey(host, server.user)));
  CHECK(b.testConnection(&err));

  // STARTTLS rejected by server -> no plaintext LOGIN ever sent.
  MockImapServer tlsReject;
  CHECK(tlsReject.start());
  MemoryCredentialStore tlsCreds;
  ImapSource t1(host, tlsReject.port(), QStringLiteral("starttls"),
                tlsReject.user, &tlsCreds);
  CHECK(t1.setPassword(QStringLiteral("good"), &err));
  CHECK(!t1.testConnection(&err));
  CHECK(err.contains(QStringLiteral("STARTTLS")));
  CHECK(tlsReject.startTlsAttempts == 1);
  CHECK(tlsReject.loginAttempts == 0);
  CHECK(tlsReject.connections == 1);

  // Server says OK to STARTTLS but drops the TLS handshake -> still abort,
  // never fall back to plaintext LOGIN.
  MockImapServer tlsDrop;
  tlsDrop.tlsMode = 1;
  CHECK(tlsDrop.start());
  MemoryCredentialStore tlsCreds2;
  ImapSource t2(host, tlsDrop.port(), QStringLiteral("starttls"),
                tlsDrop.user, &tlsCreds2);
  CHECK(t2.setPassword(QStringLiteral("good"), &err));
  QElapsedTimer timer;
  timer.start();
  CHECK(!t2.testConnection(&err));
  CHECK(timer.elapsed() < 5000);
  CHECK(err.contains(QStringLiteral("STARTTLS")));
  CHECK(tlsDrop.startTlsAttempts == 1);
  CHECK(tlsDrop.loginAttempts == 0);
  CHECK(!tlsDrop.plaintextAfterTls);

  // Tag-less auth failure response still triggers the persistent lock.
  MockImapServer untagged;
  untagged.untaggedAuthFail = true;
  CHECK(untagged.start());
  MemoryCredentialStore tinyCreds;
  QTemporaryDir dir2;
  CHECK(dir2.isValid());
  apppaths::setDataDirOverride(dir2.path());
  ImapSource t3(host, untagged.port(), QStringLiteral("none"),
                untagged.user, &tinyCreds);
  CHECK(t3.setPassword(QStringLiteral("wrong"), &err));
  CHECK(!t3.testConnection(&err));
  CHECK(err.contains(QStringLiteral("인증")));
  CHECK(t3.isLocked());
  CHECK(imapLockedPersisted(host, untagged.user));
  CHECK(untagged.loginAttempts == 1);
  CHECK(untagged.connections == 1);
  return g_failures;
}
