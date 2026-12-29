#include "ui/SettingsDrawer.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "ui/ToggleSwitch.h"

QWidget* SettingsDrawer::buildLlmPage() {
  auto* page = new QWidget();
  page->setObjectName(QStringLiteral("drawerPage"));
  auto* v = new QVBoxLayout(page);
  v->setContentsMargins(16, 10, 16, 12);
  v->setSpacing(8);
  v->addWidget(makeHint(
      QStringLiteral("사내 로컬 Qwen (OpenAI 호환) — Sol Chat과 동일한 설정. "
                     "비워 두면 AI 기능만 꺼지고 읽기·검색·백업은 그대로 "
                     "동작합니다."),
      page));
  v->addWidget(makeLabel(QStringLiteral("Base URL"), page));
  m_baseUrl = makeField(page, QStringLiteral("http://127.0.0.1:8000/v1"));
  v->addWidget(m_baseUrl);
  v->addWidget(makeLabel(QStringLiteral("API Key (선택)"), page));
  m_apiKey = makeField(page, QStringLiteral("비어 있어도 됨"));
  m_apiKey->setEchoMode(QLineEdit::Password);
  v->addWidget(m_apiKey);
  v->addWidget(makeLabel(QStringLiteral("Model ID"), page));
  auto* modelRow = new QHBoxLayout();
  modelRow->setSpacing(6);
  m_modelId = makeField(page, QStringLiteral("qwen3-coder-30b-instruct"));
  modelRow->addWidget(m_modelId, 1);
  auto* fetchBtn = new QPushButton(QStringLiteral("모델 불러오기"), page);
  fetchBtn->setObjectName(QStringLiteral("secondaryBtn"));
  fetchBtn->setCursor(Qt::PointingHandCursor);
  modelRow->addWidget(fetchBtn);
  v->addLayout(modelRow);
  m_modelsCombo = new QComboBox(page);
  m_modelsCombo->setObjectName(QStringLiteral("field"));
  m_modelsCombo->hide();
  v->addWidget(m_modelsCombo);
  m_modelsMsg = makeHint(QStringLiteral(""), page);
  v->addWidget(m_modelsMsg);
  auto* thinkRow = new QHBoxLayout();
  thinkRow->setSpacing(10);
  m_thinking = new ToggleSwitch(page);
  thinkRow->addWidget(m_thinking);
  thinkRow->addWidget(makeLabel(QStringLiteral("Thinking (기본 OFF)"), page));
  thinkRow->addStretch(1);
  v->addLayout(thinkRow);
  v->addWidget(makeLabel(QStringLiteral("요청 타임아웃 (초)"), page));
  m_timeout = new QSpinBox(page);
  m_timeout->setObjectName(QStringLiteral("field"));
  m_timeout->setRange(1, 3600);
  m_timeout->setValue(30);
  m_timeout->setSuffix(QStringLiteral(" 초"));
  v->addWidget(m_timeout);
  auto* testBtn = new QPushButton(QStringLiteral("연결 테스트"), page);
  testBtn->setObjectName(QStringLiteral("secondaryBtn"));
  testBtn->setCursor(Qt::PointingHandCursor);
  v->addWidget(testBtn);
  m_llmStatus = new QLabel(QStringLiteral(""), page);
  m_llmStatus->setObjectName(QStringLiteral("statusMsg"));
  m_llmStatus->setWordWrap(true);
  v->addWidget(m_llmStatus);
  v->addStretch(1);
  connect(fetchBtn, &QPushButton::clicked, this,
          &SettingsDrawer::onFetchModels);
  connect(testBtn, &QPushButton::clicked, this, &SettingsDrawer::onTestLlm);
  connect(m_modelsCombo, &QComboBox::currentTextChanged, this,
          [this](const QString& text) {
            if (!text.isEmpty()) {
              m_modelId->setText(text);
            }
          });
  return page;
}
