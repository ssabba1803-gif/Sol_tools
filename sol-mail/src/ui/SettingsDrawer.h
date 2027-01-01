#pragma once

#include <QFrame>
#include <QStringList>

#include "core/AppSettings.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTimeEdit;
class ToggleSwitch; class NaverImapPanel;

class SettingsDrawer : public QFrame {
  Q_OBJECT
 public:
  explicit SettingsDrawer(QWidget* parent = nullptr);
  void load(const AppSettings& s);
  AppSettings collect() const;
  void setTab(int index);
  int tab() const;
  int tabCount() const { return 3; }
  void setAccountStatus(bool ok, const QString& msg);
  void setLlmStatus(bool ok, const QString& msg);
  void setModels(const QStringList& ids);
  void setModelsStatus(const QString& msg, bool ok);
  void setBackupStatus(bool ok, const QString& msg);
  void setBusy(bool busy);
  // Chat transcript line ("나", "AI", "·" for latency notes).
  void appendChatLine(const QString& who, const QString& text);
  void setChatBusy(bool busy);
  QPushButton* tabButton(int i) const { return m_tabBtn[i]; }
  NaverImapPanel* naverPanel() const { return m_naver; }
  QComboBox* kindCombo() const { return m_kind; }
  QLabel* accountStatusLabel() const { return m_accountStatus; }
  QLabel* backupStatusLabel() const { return m_backupStatus; }
  QPushButton* pstButton() const { return m_pstBtn; }
  QLabel* pstHint() const { return m_pstHint; }
  QPushButton* pstImportButton() const { return m_pstImportBtn; }
  QLabel* pstImportHint() const { return m_pstImportHint; }
  QPlainTextEdit* chatLog() const { return m_chatLog; }
  QLineEdit* chatInput() const { return m_chatInput; }
  QPushButton* chatSendButton() const { return m_chatSend; }

 signals:
  void saveRequested(const AppSettings& s);
  void closeRequested();
  void testAccountRequested(const AppSettings& s);
  void testLlmRequested(const QString& baseUrl, const QString& apiKey);
  void fetchModelsRequested(const QString& baseUrl, const QString& apiKey);
  void chatTestRequested(const QString& question);
  void backupNowRequested();
  void installScheduleRequested();
  void cleanupScanRequested();
  void pstBackupRequested();
  void pstImportRequested();
  void naverSyncRequested();
  void naverDisconnectRequested();
  void naverRestoreRequested();

 private slots:
  void onSave();
  void onTestAccount();
  void onTestLlm();
  void onFetchModels();
  void onChatSend();
  void onKindChanged();

 private:
  QWidget* buildAccountPage();
  QWidget* buildLlmPage();
  QWidget* buildBackupPage();
  static QLabel* makeLabel(const QString& text, QWidget* parent);
  static QLabel* makeHint(const QString& text, QWidget* parent);
  static QLineEdit* makeField(QWidget* parent, const QString& placeholder);
  void updateKindFields();
  static void setStatus(QLabel* label, bool ok, const QString& msg);

  QPushButton* m_tabBtn[3] = {nullptr, nullptr, nullptr};
  QStackedWidget* m_stack = nullptr;
  // account
  QComboBox* m_kind = nullptr;
  QLabel* m_kindHint = nullptr;
  QWidget* m_emlBox = nullptr;
  QLineEdit* m_emlFolder = nullptr;
  NaverImapPanel* m_naver = nullptr;
  QLabel* m_accountHint = nullptr;
  QCheckBox* m_syncInbox = nullptr;
  QCheckBox* m_syncSent = nullptr;
  QLineEdit* m_syncFolders = nullptr;
  QLabel* m_accountStatus = nullptr;
  QPushButton* m_testAccountBtn = nullptr;
  // llm
  QLineEdit* m_baseUrl = nullptr;
  QLineEdit* m_apiKey = nullptr;
  QLineEdit* m_modelId = nullptr;
  QComboBox* m_modelsCombo = nullptr;
  QLabel* m_modelsMsg = nullptr;
  ToggleSwitch* m_thinking = nullptr;
  QSpinBox* m_timeout = nullptr;
  QLabel* m_llmStatus = nullptr;
  QPlainTextEdit* m_chatLog = nullptr;
  QLineEdit* m_chatInput = nullptr;
  QPushButton* m_chatSend = nullptr;
  bool m_chatBusy = false;
  // backup
  QLineEdit* m_backupDir = nullptr;
  QComboBox* m_period = nullptr;
  QTimeEdit* m_backupTime = nullptr;
  QTimeEdit* m_scanTime = nullptr;
  ToggleSwitch* m_toast = nullptr;
  QLabel* m_backupStatus = nullptr;
  QPushButton* m_backupBtn = nullptr;
  QPushButton* m_scanBtn = nullptr;
  QPushButton* m_schedBtn = nullptr;
  QPushButton* m_pstBtn = nullptr;
  QLabel* m_pstHint = nullptr;
  QPushButton* m_pstImportBtn = nullptr;
  QLabel* m_pstImportHint = nullptr;
  bool m_pstAvailable = false;
};
