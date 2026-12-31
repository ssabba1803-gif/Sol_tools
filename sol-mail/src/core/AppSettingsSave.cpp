#include <QSettings>

#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/MailTypes.h"
#include "core/SecretStore.h"

bool AppSettings::save(const QString& path) const {
  QSettings s(path, QSettings::IniFormat);
  s.beginGroup(QStringLiteral("account"));
  s.setValue(QStringLiteral("sourceKind"), sourceKind);
  s.setValue(QStringLiteral("emlFolder"), emlFolder);
  // Drop legacy IMAP keys left in older settings.ini files.
  s.remove(QStringLiteral("imapHost"));
  s.remove(QStringLiteral("imapPort"));
  s.remove(QStringLiteral("imapSecurity"));
  s.remove(QStringLiteral("imapUser"));
  s.remove(QStringLiteral("imapPwChangedAt"));
  s.setValue(QStringLiteral("syncInbox"), syncInbox);
  s.setValue(QStringLiteral("syncSent"), syncSent);
  s.setValue(QStringLiteral("syncDeleted"), syncDeleted);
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
             listModeKey(listModeFromKey(listMode)));
  s.setValue(QStringLiteral("sidebarOpen"), sidebarOpen);
  s.setValue(QStringLiteral("sidebarWidth"), sidebarWidth);
  s.setValue(QStringLiteral("listWidth"), listWidth);
  s.endGroup();
  s.sync();
  const bool iniOk = s.status() == QSettings::NoError;
  // The API key lives only in the secret store, never in the INI.
  QSettings legacy(path, QSettings::IniFormat);
  legacy.remove(QStringLiteral("llm/apiKey"));
  legacy.sync();
  SecretStore* creds = sharedSecretStore();
  bool keyOk = true;
  if (creds) {
    keyOk = apiKey.isEmpty() ? creds->remove(llmApiKeyKey(), nullptr)
                             : creds->store(llmApiKeyKey(), apiKey, nullptr);
  }
  return iniOk && keyOk;
}
