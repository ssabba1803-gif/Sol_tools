#include "core/AppSettings.h"

#include <QSettings>

#include "core/AppPaths.h"
#include "core/ImapConfig.h"
#include "core/MailTypes.h"
#include "core/SecretStore.h"

int AppSettings::clampTimeout(int sec) {
  return qBound(1, sec, 3600);
}

bool isListModeAi(const QString& mode) {
  return listModeFromKey(mode) == ListMode::ByPriority;
}

AppSettings AppSettings::load(const QString& path) {
  QSettings s(path, QSettings::IniFormat);
  AppSettings a;
  s.beginGroup(QStringLiteral("account"));
  a.sourceKind = s.value(QStringLiteral("sourceKind"), a.sourceKind).toString();
  // The old "imap" kind was removed in v1.3: fall back to Classic Outlook COM.
  if (a.sourceKind.trimmed().toLower() == QStringLiteral("imap")) {
    a.sourceKind = QStringLiteral("com");
  }
  a.emlFolder = s.value(QStringLiteral("emlFolder")).toString();
  a.syncInbox = s.value(QStringLiteral("syncInbox"), true).toBool();
  a.syncSent = s.value(QStringLiteral("syncSent"), true).toBool();
  a.syncDeleted = s.value(QStringLiteral("syncDeleted"), true).toBool();
  a.syncFolders = s.value(QStringLiteral("syncFolders")).toString();
  s.endGroup();
  s.beginGroup(QStringLiteral("naver"));
  a.naverImapHost =
      s.value(QStringLiteral("host"), a.naverImapHost).toString().trimmed();
  a.naverImapPort = s.value(QStringLiteral("port"), a.naverImapPort).toInt();
  a.naverImapAccount =
      s.value(QStringLiteral("account")).toString().trimmed();
  a.naverImapRecent =
      s.value(QStringLiteral("recent"), a.naverImapRecent).toInt();
  s.endGroup();
  if (a.naverImapHost.isEmpty()) {
    a.naverImapHost = QStringLiteral("imap.naver.com");
  }
  if (a.naverImapPort < 1 || a.naverImapPort > 65535) {
    a.naverImapPort = 993;
  }
  a.naverImapRecent = qBound(1, a.naverImapRecent, 5000);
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
  a.sidebarWidth =
      s.value(QStringLiteral("sidebarWidth"), a.sidebarWidth).toInt();
  a.listWidth = s.value(QStringLiteral("listWidth"), a.listWidth).toInt();
  s.endGroup();
  if (a.backupDir.trimmed().isEmpty()) {
    a.backupDir = apppaths::defaultBackupDir();
  }
  SecretStore* creds = sharedSecretStore();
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
  const bool imapCred = creds && !a.naverImapAccount.isEmpty();
  a.naverImapPassword =
      imapCred ? creds->load(imapPasswordKey(a.naverImapHost,
                                            a.naverImapAccount),
                             nullptr)
               : QString();
  return a;
}
