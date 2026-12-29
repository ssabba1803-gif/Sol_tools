#include "core/AppSettings.h"

#include <QSettings>

#include <memory>

#include "core/AppPaths.h"
#include "core/CredentialStore.h"

namespace {
// Windows: DPAPI-backed store; Linux/tests: one process-wide memory store so
// save() then load() still round-trips without writing the key to INI.
CredentialStore* settingsSecretStore() {
#ifdef Q_OS_WIN
  static std::unique_ptr<CredentialStore> store = createCredentialStore();
  return store.get();
#else
  static MemoryCredentialStore store;
  return &store;
#endif
}
}  // namespace

int AppSettings::clampTimeout(int sec) {
  return qBound(1, sec, 3600);
}

bool isListModeAi(const QString& mode) {
  return mode != QStringLiteral("date");
}

AppSettings AppSettings::load(const QString& path) {
  QSettings s(path, QSettings::IniFormat);
  AppSettings a;
  s.beginGroup(QStringLiteral("account"));
  a.sourceKind = s.value(QStringLiteral("sourceKind"), a.sourceKind).toString();
  a.emlFolder = s.value(QStringLiteral("emlFolder")).toString();
  a.imapHost = s.value(QStringLiteral("imapHost")).toString();
  a.imapPort = s.value(QStringLiteral("imapPort"), a.imapPort).toInt();
  a.imapSecurity =
      s.value(QStringLiteral("imapSecurity"), a.imapSecurity).toString();
  a.imapUser = s.value(QStringLiteral("imapUser")).toString();
  a.imapPwChangedAt =
      s.value(QStringLiteral("imapPwChangedAt")).toString();
  a.syncInbox = s.value(QStringLiteral("syncInbox"), true).toBool();
  a.syncSent = s.value(QStringLiteral("syncSent"), true).toBool();
  a.syncFolders = s.value(QStringLiteral("syncFolders")).toString();
  s.endGroup();
  s.beginGroup(QStringLiteral("llm"));
  a.baseUrl = s.value(QStringLiteral("baseUrl")).toString();
  const QString legacyKey = s.value(QStringLiteral("apiKey")).toString();
  a.modelId = s.value(QStringLiteral("modelId")).toString();
  a.thinking = s.value(QStringLiteral("thinking"), false).toBool();
  a.maxTokens = s.value(QStringLiteral("maxTokens"), 512).toInt();
  a.temperature = s.value(QStringLiteral("temperature"), 0.1).toDouble();
  a.timeoutSec = clampTimeout(
      s.value(QStringLiteral("timeoutSec"), 30).toInt());
  s.endGroup();
  s.beginGroup(QStringLiteral("backup"));
  a.backupDir = s.value(QStringLiteral("backupDir")).toString();
  a.backupPeriod = s.value(QStringLiteral("backupPeriod"),
                           QStringLiteral("daily")).toString();
  a.backupTime =
      s.value(QStringLiteral("backupTime"), QStringLiteral("00:00"))
          .toString();
  a.weeklyScanTime =
      s.value(QStringLiteral("weeklyScanTime"), QStringLiteral("06:00"))
          .toString();
  a.autoBackup = s.value(QStringLiteral("autoBackup"), true).toBool();
  a.importantToast =
      s.value(QStringLiteral("importantToast"), false).toBool();
  s.endGroup();
  s.beginGroup(QStringLiteral("ui"));
  a.listMode = s.value(QStringLiteral("listMode"), QStringLiteral("ai"))
                   .toString();
  a.sidebarOpen = s.value(QStringLiteral("sidebarOpen"), true).toBool();
  s.endGroup();
  if (a.backupDir.trimmed().isEmpty()) {
    a.backupDir = apppaths::defaultBackupDir();
  }
  CredentialStore* creds = settingsSecretStore();
  QString storedKey = creds ? creds->load(llmApiKeyKey(), nullptr) : QString();
  // Migrate a legacy plaintext key out of settings.ini into the store.
  if (storedKey.isEmpty() && !legacyKey.isEmpty() && creds &&
      creds->store(llmApiKeyKey(), legacyKey, nullptr)) {
    storedKey = legacyKey;
    QSettings ws(path, QSettings::IniFormat);
    ws.remove(QStringLiteral("llm/apiKey"));
    ws.sync();
  }
  a.apiKey = !storedKey.isEmpty() ? storedKey : legacyKey;
  return a;
}

bool AppSettings::save(const QString& path) const {
  QSettings s(path, QSettings::IniFormat);
  s.beginGroup(QStringLiteral("account"));
  s.setValue(QStringLiteral("sourceKind"), sourceKind);
  s.setValue(QStringLiteral("emlFolder"), emlFolder);
  s.setValue(QStringLiteral("imapHost"), imapHost);
  s.setValue(QStringLiteral("imapPort"), imapPort);
  s.setValue(QStringLiteral("imapSecurity"), imapSecurity);
  s.setValue(QStringLiteral("imapUser"), imapUser);
  s.setValue(QStringLiteral("imapPwChangedAt"), imapPwChangedAt);
  s.setValue(QStringLiteral("syncInbox"), syncInbox);
  s.setValue(QStringLiteral("syncSent"), syncSent);
  s.setValue(QStringLiteral("syncFolders"), syncFolders);
  s.endGroup();
  s.beginGroup(QStringLiteral("llm"));
  s.setValue(QStringLiteral("baseUrl"), baseUrl);
  s.setValue(QStringLiteral("modelId"), modelId);
  s.setValue(QStringLiteral("thinking"), thinking);
  s.setValue(QStringLiteral("maxTokens"), maxTokens);
  s.setValue(QStringLiteral("temperature"), temperature);
  s.setValue(QStringLiteral("timeoutSec"), clampTimeout(timeoutSec));
  s.endGroup();
  s.beginGroup(QStringLiteral("backup"));
  s.setValue(QStringLiteral("backupDir"),
             backupDir.trimmed().isEmpty() ? apppaths::defaultBackupDir()
                                           : backupDir);
  s.setValue(QStringLiteral("backupPeriod"), backupPeriod);
  s.setValue(QStringLiteral("backupTime"), backupTime);
  s.setValue(QStringLiteral("weeklyScanTime"), weeklyScanTime);
  s.setValue(QStringLiteral("autoBackup"), autoBackup);
  s.setValue(QStringLiteral("importantToast"), importantToast);
  s.endGroup();
  s.beginGroup(QStringLiteral("ui"));
  s.setValue(QStringLiteral("listMode"),
             isListModeAi(listMode) ? QStringLiteral("ai")
                                    : QStringLiteral("date"));
  s.setValue(QStringLiteral("sidebarOpen"), sidebarOpen);
  s.endGroup();
  s.sync();
  const bool iniOk = s.status() == QSettings::NoError;
  // The API key lives only in the credential store, never in the INI.
  QSettings legacy(path, QSettings::IniFormat);
  legacy.remove(QStringLiteral("llm/apiKey"));
  legacy.sync();
  CredentialStore* creds = settingsSecretStore();
  bool keyOk = true;
  if (creds) {
    keyOk = apiKey.isEmpty() ? creds->remove(llmApiKeyKey(), nullptr)
                             : creds->store(llmApiKeyKey(), apiKey, nullptr);
  }
  return iniOk && keyOk;
}
