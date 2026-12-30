#pragma once

#include <QString>

// Local settings. Secrets (IMAP password, API key) are never stored here
// except the local LLM API key, which Sol Chat also keeps in settings.ini.
struct AppSettings {
  // --- account ---
  QString sourceKind = QStringLiteral("eml");  // com | imap | eml
  QString emlFolder;
  QString imapHost;
  int imapPort = 993;
  QString imapSecurity = QStringLiteral("ssl");  // ssl | starttls | none
  QString imapUser;
  QString imapPwChangedAt;  // YYYY-MM-DD, optional reminder date

  // --- sync folders (INBOX + Sent by default) ---
  bool syncInbox = true;
  bool syncSent = true;
  QString syncFolders;  // extra folder names, comma separated

  // --- local LLM (OpenAI compatible Qwen) ---
  QString baseUrl;
  QString apiKey;
  QString modelId;
  bool thinking = false;
  int maxTokens = 512;
  double temperature = 0.1;
  int timeoutSec = 30;

  // --- backup / cleanup ---
  QString backupDir;
  QString backupPeriod = QStringLiteral("daily");  // daily|weekdays|weekly
  QString backupTime = QStringLiteral("00:00");
  QString weeklyScanTime = QStringLiteral("06:00");
  bool autoBackup = true;
  bool importantToast = false;  // OS toast popup for 🔴 Now (default OFF)

  // --- ui ---
  QString listMode = QStringLiteral("ai");  // ai | date | sender
  bool sidebarOpen = true;

  static AppSettings load(const QString& path);
  bool save(const QString& path) const;

  static int clampTimeout(int sec);
};

bool isListModeAi(const QString& mode);
