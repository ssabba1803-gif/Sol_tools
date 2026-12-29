#include "core/CredentialStore.h"

#include <QDate>
#include <QDateTime>

namespace {
const QString kErrNone;
}

bool MemoryCredentialStore::store(const QString& key, const QString& secret,
                                  QString* err) {
  Q_UNUSED(err);
  if (key.trimmed().isEmpty()) {
    return false;
  }
  m_map.insert(key, secret);
  return true;
}

QString MemoryCredentialStore::load(const QString& key, QString* err) {
  Q_UNUSED(err);
  return m_map.value(key);
}

bool MemoryCredentialStore::remove(const QString& key, QString* err) {
  Q_UNUSED(err);
  m_map.remove(key);
  return true;
}

std::unique_ptr<CredentialStore> createCredentialStore() {
#ifdef Q_OS_WIN
  return createWindowsCredentialStore();
#else
  return std::make_unique<MemoryCredentialStore>();
#endif
}

QString imapCredentialKey(const QString& host, const QString& user) {
  return QStringLiteral("imap:%1@%2")
      .arg(user.trimmed().toLower(), host.trimmed().toLower());
}

QString llmApiKeyKey() {
  return QStringLiteral("llm:apiKey");
}

bool passwordRefreshDue(const QString& changedAtYmd, qint64 nowMs, int days) {
  const QDate d =
      QDate::fromString(changedAtYmd.trimmed(), QStringLiteral("yyyy-MM-dd"));
  if (!d.isValid()) {
    return false;
  }
  const QDate today =
      QDateTime::fromMSecsSinceEpoch(nowMs > 0
                                         ? nowMs
                                         : QDateTime::currentMSecsSinceEpoch())
          .date();
  return d.daysTo(today) >= days;
}
