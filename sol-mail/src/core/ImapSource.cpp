#include "core/ImapSource.h"

#include <QSettings>

#include "core/AppPaths.h"
#include "core/ErrorUtil.h"

QString imapLockKey(const QString& host, const QString& user) {
  // Same lowercase normalization as imapCredentialKey so case variants share
  // one lock flag.
  return QStringLiteral("imap_locked:") + host.trimmed().toLower() +
         QLatin1Char('|') + user.trimmed().toLower();
}

ImapSecurity parseImapSecurity(const QString& raw, bool* ok) {
  const QString s = raw.trimmed().toLower();
  if (ok) {
    *ok = true;
  }
  if (s == QLatin1String("ssl")) {
    return ImapSecurity::Ssl;
  }
  if (s == QLatin1String("starttls")) {
    return ImapSecurity::StartTls;
  }
  if (s == QLatin1String("none") ||
      s == QStringLiteral("없음")) {
    return ImapSecurity::PlainLocal;
  }
  if (ok) {
    *ok = false;
  }
  return ImapSecurity::Ssl;
}

bool imapPlainHostAllowed(const QString& host) {
  const QString h = host.trimmed().toLower();
  return h == QLatin1String("localhost") || h == QLatin1String("127.0.0.1") ||
         h == QLatin1String("::1");
}

bool imapLockedPersisted(const QString& host, const QString& user) {
  if (host.trimmed().isEmpty() || user.trimmed().isEmpty()) {
    return false;
  }
  QSettings s(apppaths::settingsPath(), QSettings::IniFormat);
  return s.value(imapLockKey(host, user), false).toBool();
}

void setImapLockedPersisted(const QString& host, const QString& user,
                            bool locked) {
  if (host.trimmed().isEmpty() || user.trimmed().isEmpty()) {
    return;
  }
  QSettings s(apppaths::settingsPath(), QSettings::IniFormat);
  const QString key = imapLockKey(host, user);
  if (locked) {
    s.setValue(key, true);
  } else {
    s.remove(key);
  }
  s.sync();
}
QString ImapSource::displayName() const {
  return QStringLiteral("Exchange · IMAP");
}

ImapSource::ImapSource(const QString& host, int port, const QString& security,
                       const QString& user, CredentialStore* store)
    : m_host(host.trimmed()),
      m_port(port > 0 && port < 65536 ? port : 993),
      m_security(security.trimmed().toLower()),
      m_user(user.trimmed()),
      m_store(store) {
  if (!m_store) {
    m_ownedStore = createCredentialStore();
    m_store = m_ownedStore.get();
  }
  bool secOk = false;
  m_sec = parseImapSecurity(m_security, &secOk);
  m_secValid = secOk;
  if (m_sec == ImapSecurity::PlainLocal && !imapPlainHostAllowed(m_host)) {
    m_secValid = false;
  }
  m_locked = imapLockedPersisted(m_host, m_user);
  if (m_locked) {
    m_state = ImapAuthState::AuthFailed;
  }
}

bool ImapSource::loginOnce(QString* err) {
  if (m_inFlight) {
    setErrText(err, QStringLiteral("이미 IMAP 인증 시도가 진행 중입니다."));
    return false;
  }
  m_inFlight = true;
  const bool ok = loginOnceInner(err);
  m_inFlight = false;
  return ok;
}

ImapSource::~ImapSource() = default;

QString ImapSource::storedPassword() const {
  const bool ready = m_store && !m_host.isEmpty() && !m_user.isEmpty();
  return ready ? m_store->load(imapCredentialKey(m_host, m_user), nullptr)
               : QString();
}

bool ImapSource::hasPassword() const { return !storedPassword().isEmpty(); }

bool ImapSource::setPassword(const QString& password, QString* err) {
  if (m_host.isEmpty() || m_user.isEmpty() || !m_store) {
    setErrText(err, QStringLiteral("IMAP 서버와 계정을 먼저 입력하세요."));
    return false;
  }
  const QString key = imapCredentialKey(m_host, m_user);
  if (password.isEmpty()) {
    m_store->remove(key, err);
    m_locked = false;
    setImapLockedPersisted(m_host, m_user, false);
    m_state = ImapAuthState::NeedsPassword;
    m_lastError = QStringLiteral("비밀번호가 저장되어 있지 않습니다.");
    return true;
  }
  if (!m_store->store(key, password, err)) {
    return false;
  }
  m_locked = false;
  setImapLockedPersisted(m_host, m_user, false);
  m_state = ImapAuthState::Unknown;
  m_lastError.clear();
  return true;
}

bool ImapSource::testConnection(QString* err) {
  return loginOnce(err);
}

FetchResult ImapSource::fetchSince(qint64 sinceMs, const FolderPolicy& policy) {
  Q_UNUSED(sinceMs);
  Q_UNUSED(policy);
  FetchResult res;
  if (!loginOnce(&res.error)) {
    return res;
  }
  res.error = QStringLiteral(
      "IMAP 메일 동기화는 다음 버전에서 지원됩니다. (로그인 확인 성공)");
  return res;
}
