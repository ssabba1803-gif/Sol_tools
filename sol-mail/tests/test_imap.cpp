#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "MockImapServer.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/CredentialStore.h"
#include "core/ImapSource.h"

int runImapSecurityTests();

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  apppaths::setDataDirOverride(tmp.path());
  MockImapServer server;
  CHECK(server.start());
  MemoryCredentialStore creds;
  CHECK(creds.backendName() == QStringLiteral("memory"));
  CHECK(creds.load(QStringLiteral("missing")) == QString());
  ImapSource src(QStringLiteral("127.0.0.1"), server.port(),
                 QStringLiteral("none"), server.user, &creds);
  CHECK(src.kind() == QStringLiteral("imap"));
  CHECK(!src.hasPassword());

  // No password stored -> local failure, zero network attempts.
  QString err;
  CHECK(!src.testConnection(&err));
  CHECK(err.contains(QStringLiteral("비밀번호")));
  CHECK(src.authAttemptCount() == 0);
  CHECK(server.connections == 0);

  // Wrong password -> exactly one LOGIN attempt, then immediate lock.
  server.password = QStringLiteral("new-pass");
  CHECK(src.setPassword(QStringLiteral("wrong-pass"), &err));
  CHECK(src.hasPassword());
  CHECK(!src.testConnection(&err));
  CHECK(err.contains(QStringLiteral("인증 실패")));
  CHECK(src.isLocked());
  CHECK(src.authState() == ImapAuthState::AuthFailed);
  CHECK(src.authAttemptCount() == 1);
  CHECK(server.loginAttempts == 1);
  CHECK(server.connections == 1);

  // Locked: further test/fetch calls do ZERO retries (AD 계정 잠김 방지).
  for (int i = 0; i < 3; ++i) {
    err.clear();
    CHECK(!src.testConnection(&err));
    CHECK(err.contains(QStringLiteral("잠금")));
  }
  FolderPolicy policy;
  const FetchResult fr = src.fetchSince(0, policy);
  CHECK(!fr.ok() && fr.error.contains(QStringLiteral("잠금")));
  CHECK(src.authAttemptCount() == 1);
  CHECK(server.loginAttempts == 1);
  CHECK(server.connections == 1);

  // New password unlocks and recovers with a single new attempt.
  CHECK(src.setPassword(QStringLiteral("new-pass"), &err));
  CHECK(!src.isLocked());
  CHECK(src.testConnection(&err));
  CHECK(src.authState() == ImapAuthState::Ok);
  CHECK(src.authAttemptCount() == 2);
  CHECK(server.loginAttempts == 2);
  CHECK(server.connections == 2);
  // Authenticated fetch reaches the placeholder sync message (not auth).
  const FetchResult okFetch = src.fetchSince(0, policy);
  CHECK(!okFetch.ok() &&
        okFetch.error.contains(QStringLiteral("로그인 확인")));

  // Clearing password returns to NeedsPassword.
  CHECK(src.setPassword(QString(), &err));
  CHECK(!src.hasPassword());
  CHECK(src.authState() == ImapAuthState::NeedsPassword);

  // Secret never lands in settings.ini.
  AppSettings s;
  s.sourceKind = QStringLiteral("imap");
  s.imapHost = QStringLiteral("mail.corp.com");
  s.imapPort = 993;
  s.imapSecurity = QStringLiteral("ssl");
  s.imapUser = QStringLiteral("user@corp.com");
  s.imapPwChangedAt = QStringLiteral("2026-12-01");
  CHECK(s.save(tmp.path() + "/settings.ini"));
  QFile f(tmp.path() + "/settings.ini");
  CHECK(f.open(QIODevice::ReadOnly));
  const QByteArray ini = f.readAll();
  CHECK(!ini.contains("wrong-pass") && !ini.contains("new-pass"));
  CHECK(!ini.toLower().contains("password"));
  const AppSettings back = AppSettings::load(tmp.path() + "/settings.ini");
  CHECK(back.imapHost == s.imapHost && back.imapUser == s.imapUser);
  CHECK(back.imapPwChangedAt == s.imapPwChangedAt);
  CHECK(back.syncInbox && back.syncSent);

  // 28-day password refresh reminder.
  const qint64 nowMs =
      QDateTime(QDate(2026, 12, 30), QTime(12, 0)).toMSecsSinceEpoch();
  CHECK(!passwordRefreshDue(QStringLiteral("2026-12-30"), nowMs));
  CHECK(!passwordRefreshDue(QStringLiteral("2026-12-03"), nowMs));
  CHECK(passwordRefreshDue(QStringLiteral("2026-12-02"), nowMs));
  CHECK(passwordRefreshDue(QStringLiteral("2026-12-01"), nowMs));
  CHECK(passwordRefreshDue(QStringLiteral("2026-11-01"), nowMs));
  CHECK(!passwordRefreshDue(QString(), nowMs));
  CHECK(!passwordRefreshDue(QStringLiteral("bad-date"), nowMs));

  // Ownership: a nullptr store falls back to a safe local store.
  ImapSource standalone(QStringLiteral("127.0.0.1"), 993, QStringLiteral("ssl"),
                        QStringLiteral("u"));
  CHECK(!standalone.hasPassword());
  CHECK(standalone.displayName().contains(QStringLiteral("IMAP")));
  CHECK(runImapSecurityTests() == 0);
  return finishTest("sol_imap_tests");
}
