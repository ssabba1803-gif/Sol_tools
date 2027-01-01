#pragma once

#include <QString>

// Local settings. The LLM API key is never stored here (see SecretStore).
struct AppSettings {
  // --- account ---
  QString sourceKind = QStringLiteral("eml");  // com | eml | naver_imap
  QString emlFolder;

  // --- Naver IMAP (read-only sync + INBOX restore) ---
  QString naverImapHost = QStringLiteral("imap.naver.com");
  int naverImapPort = 993;
  QString naverImapAccount;   // id@naver.com
  QString naverImapPassword;  // SecretStore only (never settings.ini)
  int naverImapRecent = 100;

  // --- sync folders (INBOX + Sent + Deleted Items by default) ---
  bool syncInbox = true;
  bool syncSent = true;
  bool syncDeleted = true;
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
  int sidebarWidth = 214;
  int listWidth = 372;

  static AppSettings load(const QString& path);
  bool save(const QString& path) const;

  static int clampTimeout(int sec);
};

bool isListModeAi(const QString& mode);
