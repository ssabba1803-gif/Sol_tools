#include "ui/AiChatDrawer.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

AiChatDrawer::AiChatDrawer(QWidget* parent) : QFrame(parent) {
  setObjectName(QStringLiteral("aiChatDrawer"));
  setMinimumWidth(320);
  setMaximumWidth(460);
  buildUi();
  setModelInfo(QString(), QString());
}

void AiChatDrawer::buildUi() {
  auto* v = new QVBoxLayout(this);
  v->setContentsMargins(14, 12, 14, 12);
  v->setSpacing(8);
  auto* head = new QHBoxLayout();
  head->setSpacing(6);
  auto* title = new QLabel(QStringLiteral("AI 채팅"), this);
  title->setObjectName(QStringLiteral("aiChatTitle"));
  head->addWidget(title);
  head->addStretch(1);
  auto* close = new QToolButton(this);
  close->setObjectName(QStringLiteral("drawerCloseBtn"));
  close->setText(QStringLiteral("×"));
  close->setToolTip(QStringLiteral("AI 채팅 닫기"));
  close->setCursor(Qt::PointingHandCursor);
  head->addWidget(close);
  v->addLayout(head);
  m_context = new QLabel(QStringLiteral("문맥: 선택된 메일 없음"), this);
  m_context->setObjectName(QStringLiteral("aiChatContext"));
  m_context->setWordWrap(true);
  v->addWidget(m_context);
  m_modelInfo = new QLabel(this);
  m_modelInfo->setObjectName(QStringLiteral("aiChatModelInfo"));
  m_modelInfo->setWordWrap(true);
  v->addWidget(m_modelInfo);
  m_log = new QPlainTextEdit(this);
  m_log->setObjectName(QStringLiteral("aiChatLog"));
  m_log->setReadOnly(true);
  v->addWidget(m_log, 1);
  buildActionCard(v);
  auto* row = new QHBoxLayout();
  row->setSpacing(6);
  m_input = new QLineEdit(this);
  m_input->setObjectName(QStringLiteral("aiChatInput"));
  m_input->setPlaceholderText(
      QStringLiteral("메일 요약·할 일·답장 초안·검색·명령"));
  row->addWidget(m_input, 1);
  m_send = new QPushButton(QStringLiteral("보내기"), this);
  m_send->setObjectName(QStringLiteral("primaryBtn"));
  m_send->setCursor(Qt::PointingHandCursor);
  row->addWidget(m_send);
  v->addLayout(row);
  auto* foot = new QHBoxLayout();
  foot->setSpacing(6);
  auto* hint = new QLabel(QStringLiteral("답장은 복사만 — 발송 없음"), this);
  hint->setObjectName(QStringLiteral("aiActionHint"));
  foot->addWidget(hint);
  foot->addStretch(1);
  m_copy = new QPushButton(QStringLiteral("응답 복사"), this);
  m_copy->setObjectName(QStringLiteral("secondaryBtn"));
  m_copy->setCursor(Qt::PointingHandCursor);
  foot->addWidget(m_copy);
  v->addLayout(foot);
  connect(m_send, &QPushButton::clicked, this, &AiChatDrawer::onSend);
  connect(m_input, &QLineEdit::returnPressed, this, &AiChatDrawer::onSend);
  connect(m_runBtn, &QPushButton::clicked, this, &AiChatDrawer::onRun);
  connect(m_cancelBtn, &QPushButton::clicked, this, &AiChatDrawer::onCancel);
  connect(m_copy, &QPushButton::clicked, this, &AiChatDrawer::onCopy);
  connect(close, &QToolButton::clicked, this, &AiChatDrawer::closeRequested);
}

void AiChatDrawer::setContextBrief(const QString& text) {
  m_contextBrief = text.trimmed();
  m_context->setText(
      QStringLiteral("문맥: ") +
      (m_contextBrief.isEmpty() ? QStringLiteral("선택된 메일 없음")
                                : m_contextBrief));
  m_context->setToolTip(m_contextBrief);
}
