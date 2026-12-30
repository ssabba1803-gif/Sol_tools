#include "ui/SettingsDrawer.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

#include "core/PromptBuilder.h"
#include "ui/ToggleSwitch.h"

SettingsDrawer::SettingsDrawer(QWidget* parent) : QFrame(parent) {
  setObjectName(QStringLiteral("settingsDrawer"));
  setAttribute(Qt::WA_StyledBackground, true);
  setFixedWidth(368);
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(0, 0, 0, 0);
  outer->setSpacing(0);

  auto* head = new QLabel(QStringLiteral("모델 설정 (로컬 저장)"), this);
  head->setObjectName(QStringLiteral("drawerTitle"));
  head->setContentsMargins(18, 12, 18, 8);
  outer->addWidget(head);

  auto* scroll = new QScrollArea(this);
  scroll->setWidgetResizable(true);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  auto* content = new QWidget(scroll);
  content->setObjectName(QStringLiteral("settingsDrawer"));
  m_root = new QVBoxLayout(content);
  m_root->setContentsMargins(18, 4, 18, 16);
  m_root->setSpacing(10);

  auto addDivider = [this, content]() {
    auto* line = new QFrame(content);
    line->setObjectName(QStringLiteral("divider"));
    line->setFixedHeight(1);
    m_root->addWidget(line);
  };
  m_root->addWidget(buildModelSection());
  addDivider();
  m_root->addWidget(buildPromptSection());
  addDivider();
  m_root->addWidget(buildAgentSection());
  addDivider();
  m_root->addWidget(buildNotifySection());
  addDivider();
  m_root->addWidget(buildSshSection());
  addDivider();
  m_root->addWidget(buildHistorySection());
  m_root->addStretch(1);
  scroll->setWidget(content);
  outer->addWidget(scroll, 1);

  m_delAllTimer = new QTimer(this);
  m_delAllTimer->setSingleShot(true);
  m_delAllTimer->setInterval(3000);
  connect(m_delAllTimer, &QTimer::timeout, this,
          &SettingsDrawer::resetDeleteAllConfirm);
}

QLabel* SettingsDrawer::makeLabel(const QString& text) {
  auto* l = new QLabel(text, this);
  l->setObjectName(QStringLiteral("fieldLabel"));
  l->setWordWrap(true);
  return l;
}

void SettingsDrawer::onSave() { emit saveRequested(collect()); }

void SettingsDrawer::onTest() {
  emit testRequested(m_baseUrl->text().trimmed(), m_apiKey->text(),
                     m_modelId->text().trimmed());
}

void SettingsDrawer::onFetch() {
  emit fetchModelsRequested(m_baseUrl->text().trimmed(), m_apiKey->text());
}

void SettingsDrawer::setTestStatus(bool ok, const QString& msg) {
  m_testMsg->setText(QStringLiteral("최근 테스트: %1").arg(msg));
  m_testMsg->setStyleSheet(
      ok ? QStringLiteral("color:#4ADE80;") : QStringLiteral("color:#F87171;"));
}

void SettingsDrawer::setModels(const QStringList& ids) {
  m_models->clear();
  m_models->addItems(ids);
  m_models->setVisible(!ids.isEmpty());
  m_modelsMsg->setText(
      QStringLiteral("모델 %1개 불러옴 — 선택하면 Model ID에 적용").arg(ids.size()));
  m_modelsMsg->setStyleSheet(QStringLiteral("color:#86A99A;"));
}

void SettingsDrawer::setModelsStatus(const QString& msg, bool ok) {
  m_modelsMsg->setText(msg);
  m_modelsMsg->setStyleSheet(
      ok ? QStringLiteral("color:#86A99A;") : QStringLiteral("color:#F87171;"));
}

void SettingsDrawer::setPreset(int preset) {
  m_preset = qBound(0, preset, 3);
  for (int i = 0; i < 4; ++i) {
    m_presetBtn[i]->setChecked(i == m_preset);
  }
  if (m_preset == 3) {
    return;
  }
  m_loadingPrompt = true;
  m_prompt->setPlainText(api::presetText(m_preset));
  m_loadingPrompt = false;
}

void SettingsDrawer::onPresetClicked(int preset) {
  if (preset == 3) {
    m_preset = 3;
    onPromptEdited();
    m_prompt->setFocus();
    return;
  }
  setPreset(preset);
}

void SettingsDrawer::onPromptEdited() {
  if (m_loadingPrompt) {
    return;
  }
  if (m_preset != 3) {
    m_preset = 3;
    for (int i = 0; i < 4; ++i) {
      m_presetBtn[i]->setChecked(i == 3);
    }
  }
}
