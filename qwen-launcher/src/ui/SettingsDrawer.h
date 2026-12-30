#pragma once

#include <QFrame>
#include <QStringList>
#include <QVector>

#include "core/ChatTypes.h"
#include "core/Settings.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTimer;
class ToggleSwitch;
class QVBoxLayout;

class SettingsDrawer : public QFrame {
  Q_OBJECT
 public:
  explicit SettingsDrawer(QWidget* parent = nullptr);

  void load(const AppSettings& s);
  AppSettings collect() const;
  void setModels(const QStringList& ids);
  void setModelsStatus(const QString& msg, bool ok);
  void setTestStatus(bool ok, const QString& msg);
  void setConversations(const QVector<ConversationSummary>& items,
                        const QString& currentId);
  void resetDeleteAllConfirm();
  void setWorkDir(const QString& dir);

 signals:
  void saveRequested(const AppSettings& s);
  void fetchModelsRequested(const QString& baseUrl, const QString& apiKey);
  void testRequested(const QString& baseUrl, const QString& apiKey,
                     const QString& modelId);
  void conversationOpenRequested(const QString& id);
  void conversationDeleteRequested(const QString& id);
  void deleteAllRequested();

 private slots:
  void onPresetClicked(int preset);
  void onPromptEdited();
  void onSave();
  void onTest();
  void onFetch();
  void onConvOpen();
  void onConvDelete();
  void onDeleteAll();

 private:
  QWidget* buildModelSection();
  QWidget* buildPromptSection();
  QWidget* buildNotifySection();
  QWidget* buildHistorySection();
  QWidget* buildSshSection();
  QWidget* buildAgentSection();
  QLabel* makeLabel(const QString& text);
  void setPreset(int preset);

  QLineEdit* m_baseUrl = nullptr;
  QLineEdit* m_apiKey = nullptr;
  QLineEdit* m_modelId = nullptr;
  QComboBox* m_models = nullptr;
  QLabel* m_modelsMsg = nullptr;
  ToggleSwitch* m_thinking = nullptr;
  ToggleSwitch* m_bypassProxy = nullptr;
  ToggleSwitch* m_allowSelfSigned = nullptr;
  QSpinBox* m_maxTokens = nullptr;
  QDoubleSpinBox* m_temperature = nullptr;
  QLabel* m_testMsg = nullptr;
  QPushButton* m_presetBtn[4] = {nullptr, nullptr, nullptr, nullptr};
  QPlainTextEdit* m_prompt = nullptr;
  QSpinBox* m_historyTurns = nullptr;
  ToggleSwitch* m_quiet = nullptr;
  ToggleSwitch* m_toast = nullptr;
  QComboBox* m_convList = nullptr;
  QPushButton* m_convOpen = nullptr;
  QPushButton* m_convDel = nullptr;
  QPushButton* m_delAll = nullptr;
  QTimer* m_delAllTimer = nullptr;
  QLineEdit* m_sshHost = nullptr;
  QLineEdit* m_pathMap = nullptr;
  ToggleSwitch* m_autoMode = nullptr;
  QSpinBox* m_maxSteps = nullptr;
  QLineEdit* m_workDir = nullptr;
  QVBoxLayout* m_root = nullptr;
  QVector<ConversationSummary> m_convs;
  int m_preset = 0;
  bool m_loadingPrompt = false;
  bool m_delAllArmed = false;
};
