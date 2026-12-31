#include "ui/SettingsDrawer.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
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
      QStringLiteral("사내 로컬 Qwen (OpenAI 호환) — 비워 두면 AI 기능만 "
                     "꺼지고 읽기·검색·백업은 그대로 동작합니다."),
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
  v->addWidget(makeLabel(QStringLiteral("테스트 채팅 (실제 응답 확인)"),
                         page));
  m_chatLog = new QPlainTextEdit(page);
  m_chatLog->setObjectName(QStringLiteral("chatLog"));
  m_chatLog->setReadOnly(true);
  m_chatLog->setMinimumHeight(130);
  m_chatLog->setPlaceholderText(
      QStringLiteral("여기에 질문과 응답이 표시됩니다.\n"
                     "예: 연결됐어? 한 문장으로 답해줘."));
  v->addWidget(m_chatLog);
  auto* chatRow = new QHBoxLayout();
  chatRow->setSpacing(6);
  m_chatInput = makeField(page, QStringLiteral("한 줄 질문 입력 후 Enter"));
  chatRow->addWidget(m_chatInput, 1);
  m_chatSend = new QPushButton(QStringLiteral("보내기"), page);
  m_chatSend->setObjectName(QStringLiteral("secondaryBtn"));
  m_chatSend->setCursor(Qt::PointingHandCursor);
  chatRow->addWidget(m_chatSend);
  v->addLayout(chatRow);
  v->addWidget(makeHint(
      QStringLiteral("응답 시간과 실패 사유가 함께 표시됩니다. Base URL·Model "
                     "ID는 위 칸의 현재 값으로 요청합니다."),
      page));
  v->addStretch(1);
  connect(fetchBtn, &QPushButton::clicked, this,
          &SettingsDrawer::onFetchModels);
  connect(testBtn, &QPushButton::clicked, this, &SettingsDrawer::onTestLlm);
  connect(m_chatSend, &QPushButton::clicked, this,
          &SettingsDrawer::onChatSend);
  connect(m_chatInput, &QLineEdit::returnPressed, this,
          &SettingsDrawer::onChatSend);
  connect(m_modelsCombo, &QComboBox::currentTextChanged, this,
          [this](const QString& text) {
            if (!text.isEmpty()) {
              m_modelId->setText(text);
            }
          });
  return page;
}

void SettingsDrawer::appendChatLine(const QString& who, const QString& text) {
  if (!m_chatLog) {
    return;
  }
  m_chatLog->appendPlainText(QStringLiteral("%1  %2").arg(who, text));
}

void SettingsDrawer::setChatBusy(bool busy) {
  m_chatBusy = busy;
  if (m_chatSend) {
    m_chatSend->setEnabled(!busy);
  }
  if (m_chatInput) {
    m_chatInput->setEnabled(!busy);
  }
}
