#pragma once

#include <QHash>
#include <QString>
#include <memory>

// Secret storage for the local LLM API key. The key is never written to
// settings.ini, logs or source: Windows uses DPAPI (current-user),
// Linux/tests keep it in an in-memory-only store.
class SecretStore {
 public:
  virtual ~SecretStore() = default;
  virtual QString backendName() const = 0;
  virtual bool store(const QString& key, const QString& secret,
                     QString* err) = 0;
  virtual QString load(const QString& key, QString* err) = 0;
  virtual bool remove(const QString& key, QString* err) = 0;
};

class MemorySecretStore : public SecretStore {
 public:
  QString backendName() const override { return QStringLiteral("memory"); }
  bool store(const QString& key, const QString& secret,
             QString* err) override;
  QString load(const QString& key, QString* err = nullptr) override;
  bool remove(const QString& key, QString* err) override;
  int size() const { return int(m_map.size()); }

 private:
  QHash<QString, QString> m_map;
};

std::unique_ptr<SecretStore> createSecretStore();
#ifdef Q_OS_WIN
std::unique_ptr<SecretStore> createWindowsSecretStore();
#endif

// Process-wide store used by AppSettings load/save (Windows DPAPI-backed,
// in-memory elsewhere) so a saved key round-trips within the run.
SecretStore* sharedSecretStore();

// Key under which the local LLM API key is kept (never in settings.ini).
QString llmApiKeyKey();
