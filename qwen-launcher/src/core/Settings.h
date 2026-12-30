#pragma once

#include <QString>

struct AppSettings {
  QString baseUrl;  // empty by default -> zero network requests
  QString apiKey;
  QString modelId = QStringLiteral("qwen3-coder-30b-instruct");
  bool thinking = false;       // Qwen3 thinking OFF for speed
  int maxTokens = 4096;
  double temperature = 0.2;
  bool quietNotify = true;     // icon badge + taskbar flash (no popup)
  bool toastPopup = false;     // OS toast popup OFF by default
  QString sshHost;             // user@host for optional Linux make runs
  QString pathMap;             // e.g. "Z:\\ -> /home/sol/work/"
  int promptPreset = 0;        // 0 slim, 1 rtl, 2 doc/mail, 3 custom
  QString customPrompt;
  int maxHistoryTurns = 6;     // token-saving history window
  int fontPx = 13;             // chat body font size (Ctrl+wheel)
  bool autoMode = false;       // false = confirm first, true = auto run
  int maxAutoSteps = 8;        // Auto mode tool-step cap (1..32)
  QString workDir;             // agent workspace root (read/edit limit)
  bool bypassProxy = true;     // direct intranet connection (no system proxy)
  bool allowSelfSigned = false;  // accept intranet self-signed TLS certs

  static AppSettings load(const QString& file);
  void save(const QString& file) const;
};
