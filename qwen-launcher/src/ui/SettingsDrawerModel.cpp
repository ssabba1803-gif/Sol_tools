#include "ui/SettingsDrawer.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "core/PromptBuilder.h"
#include "ui/ToggleSwitch.h"

QWidget* SettingsDrawer::buildModelSection() {
  auto* w = new QWidget(this);
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(6);

  v->addWidget(makeLabel(
      QStringLiteral("Base URL (사내 로컬 Qwen 전용 · 비우면 100% 오프라인)")));
  m_baseUrl = new QLineEdit(w);
  m_baseUrl->setObjectName(QStringLiteral("field"));
  m_baseUrl->setPlaceholderText(QStringLiteral("http://사내IP:포트/v1"));
  v->addWidget(m_baseUrl);
  v->addWidget(makeLabel(QStringLiteral(
      "⚠ http:// 는 암호화되지 않는 평문 전송입니다 — API 키와 대화 내용이 "
      "같은 네트워크에 노출될 수 있습니다. 신뢰하는 사내망에서만 쓰고, "
      "외부망이면 https:// 주소를 사용하세요.")));

  v->addWidget(makeLabel(
      QStringLiteral("API Key (선택 · 이 PC에만 저장 · 파일 권한 0600)")));
  m_apiKey = new QLineEdit(w);
  m_apiKey->setObjectName(QStringLiteral("field"));
  m_apiKey->setEchoMode(QLineEdit::Password);
  m_apiKey->setPlaceholderText(QStringLiteral("비워도 됨"));
  v->addWidget(m_apiKey);

  v->addWidget(makeLabel(QStringLiteral("Model ID")));
  m_modelId = new QLineEdit(w);
  m_modelId->setObjectName(QStringLiteral("field"));
  v->addWidget(m_modelId);

  auto* fetchBtn = new QPushButton(QStringLiteral("모델 목록 불러오기"), w);
  fetchBtn->setObjectName(QStringLiteral("secondaryBtn"));
  connect(fetchBtn, &QPushButton::clicked, this,
          &SettingsDrawer::onFetch);
  v->addWidget(fetchBtn, 0, Qt::AlignLeft);
  m_models = new QComboBox(w);
  m_models->setObjectName(QStringLiteral("field"));
  m_models->setVisible(false);
  connect(m_models, &QComboBox::activated, this,
          [this](int idx) { m_modelId->setText(m_models->itemText(idx)); });
  v->addWidget(m_models);
  m_modelsMsg = new QLabel(w);
  m_modelsMsg->setObjectName(QStringLiteral("fieldLabel"));
  m_modelsMsg->setWordWrap(true);
  v->addWidget(m_modelsMsg);

  auto* thinkRow = new QHBoxLayout();
  thinkRow->addWidget(makeLabel(
      QStringLiteral("Thinking 모드 (끄면 훨씬 빨라요)")));
  thinkRow->addStretch(1);
  m_thinking = new ToggleSwitch(w);
  thinkRow->addWidget(m_thinking);
  v->addLayout(thinkRow);

  auto* proxyRow = new QHBoxLayout();
  proxyRow->addWidget(makeLabel(
      QStringLiteral("프록시 우회 (사내 직접 연결 · HTTP_PROXY 무시)")));
  proxyRow->addStretch(1);
  m_bypassProxy = new ToggleSwitch(w);
  proxyRow->addWidget(m_bypassProxy);
  v->addLayout(proxyRow);

  auto* sslRow = new QHBoxLayout();
  sslRow->addWidget(makeLabel(
      QStringLiteral("자체서명 SSL 허용 (사내망 · 기본 끄기 권장)")));
  sslRow->addStretch(1);
  m_allowSelfSigned = new ToggleSwitch(w);
  sslRow->addWidget(m_allowSelfSigned);
  v->addLayout(sslRow);

  auto* nums = new QHBoxLayout();
  auto* left = new QVBoxLayout();
  left->addWidget(makeLabel(QStringLiteral("Max Tokens")));
  m_maxTokens = new QSpinBox(w);
  m_maxTokens->setObjectName(QStringLiteral("field"));
  m_maxTokens->setRange(1, 131072);
  m_maxTokens->setSingleStep(64);
  left->addWidget(m_maxTokens);
  auto* right = new QVBoxLayout();
  right->addWidget(makeLabel(QStringLiteral("Temperature")));
  m_temperature = new QDoubleSpinBox(w);
  m_temperature->setObjectName(QStringLiteral("field"));
  m_temperature->setRange(0.0, 2.0);
  m_temperature->setSingleStep(0.05);
  m_temperature->setDecimals(2);
  right->addWidget(m_temperature);
  nums->addLayout(left);
  nums->addLayout(right);
  v->addLayout(nums);

  auto* btns = new QHBoxLayout();
  auto* testBtn = new QPushButton(QStringLiteral("연결 테스트"), w);
  testBtn->setObjectName(QStringLiteral("secondaryBtn"));
  auto* saveBtn = new QPushButton(QStringLiteral("저장"), w);
  saveBtn->setObjectName(QStringLiteral("primaryBtn"));
  btns->addWidget(testBtn);
  btns->addWidget(saveBtn, 1);
  v->addLayout(btns);
  connect(testBtn, &QPushButton::clicked, this, &SettingsDrawer::onTest);
  connect(saveBtn, &QPushButton::clicked, this, &SettingsDrawer::onSave);

  auto* box = new QFrame(w);
  box->setObjectName(QStringLiteral("statusBox"));
  box->setAttribute(Qt::WA_StyledBackground, true);
  auto* bl = new QVBoxLayout(box);
  bl->setContentsMargins(10, 7, 10, 7);
  bl->setSpacing(2);
  m_testMsg = new QLabel(QStringLiteral("최근 테스트: 아직 없음"), box);
  m_testMsg->setObjectName(QStringLiteral("statusSub"));
  m_testMsg->setWordWrap(true);
  bl->addWidget(m_testMsg);
  v->addWidget(box);
  return w;
}
