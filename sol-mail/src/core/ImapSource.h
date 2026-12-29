#pragma once

#include <QString>

#include "core/CredentialStore.h"
#include "core/MailSource.h"

enum class ImapAuthState { Unknown, Ok, NeedsPassword, AuthFailed };
enum class ImapSecurity { Ssl, StartTls, PlainLocal };

// Strict security mode parsing: "ssl" | "starttls" | "none"/"없음".
// Plain ("none") is only valid for localhost/127.0.0.1/::1; any unknown
// value leaves *ok false so callers fail closed.
ImapSecurity parseImapSecurity(const QString& raw, bool* ok);
bool imapPlainHostAllowed(const QString& host);

// Exchange / IMAP source. Single-attempt authentication rule: on the first
// AUTH_FAILED response the source locks itself and performs zero further
// network retries (prevents AD account lockout). Entering a new password
// unlocks it again.
class ImapSource : public IMailSource {
 public:
  ImapSource(const QString& host, int port, const QString& security,
             const QString& user, CredentialStore* store = nullptr);
  ~ImapSource() override;
  QString kind() const override { return QStringLiteral("imap"); }
  QString displayName() const override;
  bool testConnection(QString* err) override;
  FetchResult fetchSince(qint64 sinceMs, const FolderPolicy& policy) override;

  bool setPassword(const QString& password, QString* err = nullptr);
  bool hasPassword() const;
  bool isLocked() const { return m_locked; }
  int authAttemptCount() const { return m_attempts; }
  ImapAuthState authState() const { return m_state; }
  QString lastError() const { return m_lastError; }

 private:
  bool loginOnce(QString* err);
  bool loginOnceInner(QString* err);
  QString storedPassword() const;

  QString m_host;
  int m_port = 993;
  QString m_security;
  QString m_user;
  CredentialStore* m_store = nullptr;
  std::unique_ptr<CredentialStore> m_ownedStore;  // owns fallback store
  ImapAuthState m_state = ImapAuthState::Unknown;
  bool m_locked = false;
  int m_attempts = 0;
  ImapSecurity m_sec = ImapSecurity::Ssl;
  bool m_secValid = false;
  bool m_inFlight = false;
  QString m_lastError;
};

// Persistent single-attempt lock flag (settings.ini key
// "imap_locked:<host>|<user>"). Cleared only when setPassword succeeds.
QString imapLockKey(const QString& host, const QString& user);
bool imapLockedPersisted(const QString& host, const QString& user);
void setImapLockedPersisted(const QString& host, const QString& user,
                            bool locked);
