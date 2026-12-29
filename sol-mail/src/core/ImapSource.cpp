#include "core/ImapSource.h"

#include <QSettings>

#include "core/AppPaths.h"
#include "core/ErrorUtil.h"

QString imapLockKey(const QString& host, const QString& user) {
  return QStringLiteral("imap_locked:") + host.trimmed() + QLatin1Char('|') +
         user.trimmed();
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
  m_locked = imapLockedPersisted(m_host, m_user);
  if (m_locked) {
    m_state = ImapAuthState::AuthFailed;
  }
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
