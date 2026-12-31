#include "core/SecretStore.h"

bool MemorySecretStore::store(const QString& key, const QString& secret,
                              QString* err) {
  Q_UNUSED(err);
  if (key.trimmed().isEmpty()) {
    return false;
  }
  m_map.insert(key, secret);
  return true;
}

QString MemorySecretStore::load(const QString& key, QString* err) {
  Q_UNUSED(err);
  return m_map.value(key);
}

bool MemorySecretStore::remove(const QString& key, QString* err) {
  Q_UNUSED(err);
  m_map.remove(key);
  return true;
}

std::unique_ptr<SecretStore> createSecretStore() {
#ifdef Q_OS_WIN
  return createWindowsSecretStore();
#else
  return std::make_unique<MemorySecretStore>();
#endif
}

SecretStore* sharedSecretStore() {
#ifdef Q_OS_WIN
  static std::unique_ptr<SecretStore> store = createSecretStore();
  return store.get();
#else
  static MemorySecretStore store;
  return &store;
#endif
}

QString llmApiKeyKey() {
  return QStringLiteral("llm:apiKey");
}
