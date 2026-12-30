#include "ui/SettingsDrawer.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "core/PromptBuilder.h"
#include "ui/ToggleSwitch.h"

void SettingsDrawer::load(const AppSettings& s) {
  m_baseUrl->setText(s.baseUrl);
  m_apiKey->setText(s.apiKey);
  m_modelId->setText(s.modelId);
  m_thinking->setChecked(s.thinking);
  m_bypassProxy->setChecked(s.bypassProxy);
  m_allowSelfSigned->setChecked(s.allowSelfSigned);
  m_maxTokens->setValue(s.maxTokens);
  m_temperature->setValue(s.temperature);
  m_quiet->setChecked(s.quietNotify);
  m_toast->setChecked(s.toastPopup);
  m_sshHost->setText(s.sshHost);
  m_pathMap->setText(s.pathMap);
  m_historyTurns->setValue(s.maxHistoryTurns);
  m_autoMode->setChecked(s.autoMode);
  m_maxSteps->setValue(s.maxAutoSteps);
  m_workDir->setText(s.workDir);
  setPreset(s.promptPreset);
  if (s.promptPreset == 3) {
    m_loadingPrompt = true;
    m_prompt->setPlainText(s.customPrompt);
    m_loadingPrompt = false;
  }
}

AppSettings SettingsDrawer::collect() const {
  AppSettings s;
  s.baseUrl = m_baseUrl->text().trimmed();
  s.apiKey = m_apiKey->text();
  s.modelId = m_modelId->text().trimmed();
  s.thinking = m_thinking->isChecked();
  s.bypassProxy = m_bypassProxy->isChecked();
  s.allowSelfSigned = m_allowSelfSigned->isChecked();
  s.maxTokens = m_maxTokens->value();
  s.temperature = m_temperature->value();
  s.quietNotify = m_quiet->isChecked();
  s.toastPopup = m_toast->isChecked();
  s.sshHost = m_sshHost->text().trimmed();
  s.pathMap = m_pathMap->text().trimmed();
  s.maxHistoryTurns = m_historyTurns->value();
  s.autoMode = m_autoMode->isChecked();
  s.maxAutoSteps = m_maxSteps->value();
  s.workDir = m_workDir->text().trimmed();
  s.promptPreset = m_preset;
  s.customPrompt =
      (m_preset == 3) ? m_prompt->toPlainText().trimmed() : QString();
  return s;
}

void SettingsDrawer::setWorkDir(const QString& dir) {
  m_workDir->setText(dir);
}

void SettingsDrawer::setConversations(
    const QVector<ConversationSummary>& items, const QString& currentId) {
  m_convs = items;
  m_convList->blockSignals(true);
  m_convList->clear();
  int current = -1;
  for (int i = 0; i < items.size(); ++i) {
    const ConversationSummary& c = items.at(i);
    const QString title = c.title.isEmpty() ? QStringLiteral("새 대화")
                                            : c.title;
    const QString when = c.updated.toString(QStringLiteral("MM-dd HH:mm"));
    m_convList->addItem(QStringLiteral("%1 · %2").arg(title, when), c.id);
    if (c.id == currentId) {
      current = i;
    }
  }
  if (current >= 0) {
    m_convList->setCurrentIndex(current);
  }
  m_convList->blockSignals(false);
  const bool has = !items.isEmpty();
  m_convList->setEnabled(has);
  m_convOpen->setEnabled(has);
  m_convDel->setEnabled(has);
  m_delAll->setEnabled(has);
  if (!has) {
    m_convList->addItem(QStringLiteral("저장된 대화 없음"), QString());
    resetDeleteAllConfirm();
  }
}

void SettingsDrawer::onConvOpen() {
  const QString id = m_convList->currentData().toString();
  if (!id.isEmpty()) {
    emit conversationOpenRequested(id);
  }
}

void SettingsDrawer::onConvDelete() {
  const QString id = m_convList->currentData().toString();
  if (!id.isEmpty()) {
    emit conversationDeleteRequested(id);
  }
}

void SettingsDrawer::resetDeleteAllConfirm() {
  m_delAllArmed = false;
  m_delAllTimer->stop();
  m_delAll->setText(QStringLiteral("전체 대화 삭제"));
}

void SettingsDrawer::onDeleteAll() {
  if (!m_delAllArmed) {
    m_delAllArmed = true;
    m_delAll->setText(QStringLiteral("한 번 더 누르면 전체 삭제"));
    m_delAllTimer->start();
    return;
  }
  resetDeleteAllConfirm();
  emit deleteAllRequested();
}
