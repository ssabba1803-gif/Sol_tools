#pragma once

#include <QFrame>
#include <QStringList>

#include "core/AppSettings.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTimeEdit;
class ToggleSwitch;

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
  void setPwAgeHint(const QString& msg, bool warn);
  void focusPasswordField();
  void setBusy(bool busy);
  QLineEdit* passwordField() const { return m_pwField; }
  QPushButton* tabButton(int i) const { return m_tabBtn[i]; }
  QComboBox* kindCombo() const { return m_kind; }
  QPushButton* pstButton() const { return m_pstBtn; }
  QLabel* pstHint() const { return m_pstHint; }

 signals:
  void saveRequested(const AppSettings& s);
  void closeRequested();
  void testAccountRequested(const AppSettings& s);
  void testLlmRequested(const QString& baseUrl, const QString& apiKey);
  void fetchModelsRequested(const QString& baseUrl, const QString& apiKey);
  void passwordChangeRequested(const QString& password);
  void backupNowRequested();
  void installScheduleRequested();
  void cleanupScanRequested();
  void pstBackupRequested();

 private slots:
  void onSave();
  void onTestAccount();
  void onTestLlm();
  void onFetchModels();
  void onSavePassword();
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
  QWidget* m_imapBox = nullptr;
  QLineEdit* m_emlFolder = nullptr;
  QLineEdit* m_imapHost = nullptr;
  QSpinBox* m_imapPort = nullptr;
  QComboBox* m_imapSec = nullptr;
  QLineEdit* m_imapUser = nullptr;
  QLineEdit* m_pwField = nullptr;
  QLineEdit* m_pwChanged = nullptr;
  QLabel* m_pwAgeHint = nullptr;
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
  bool m_pstAvailable = false;
};
