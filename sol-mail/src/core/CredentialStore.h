#pragma once

#include <QHash>
#include <QString>
#include <memory>

// Secret storage abstraction. Passwords are never written to settings.ini,
// logs or source: Windows uses DPAPI (current-user), Linux/tests use an
// in-memory-only stub.
class CredentialStore {
 public:
  virtual ~CredentialStore() = default;
  virtual QString backendName() const = 0;
  virtual bool store(const QString& key, const QString& secret,
                     QString* err) = 0;
  virtual QString load(const QString& key, QString* err) = 0;
  virtual bool remove(const QString& key, QString* err) = 0;
};

class MemoryCredentialStore : public CredentialStore {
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

std::unique_ptr<CredentialStore> createCredentialStore();
#ifdef Q_OS_WIN
std::unique_ptr<CredentialStore> createWindowsCredentialStore();
#endif

QString imapCredentialKey(const QString& host, const QString& user);
// Key under which the local LLM API key is kept (never in settings.ini).
QString llmApiKeyKey();

// Password age reminder (28~30 day cycle). Invalid/empty date -> not due.
bool passwordRefreshDue(const QString& changedAtYmd, qint64 nowMs,
                        int days = 28);
