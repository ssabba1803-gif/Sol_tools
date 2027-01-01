#include "ui/SettingsDrawer.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTimeEdit>
#include <QToolButton>
#include <QVBoxLayout>

SettingsDrawer::SettingsDrawer(QWidget* parent) : QFrame(parent) {
  setObjectName(QStringLiteral("settingsDrawer"));
  setAttribute(Qt::WA_StyledBackground, true);
  setFixedWidth(408);
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(0, 0, 0, 0);
  outer->setSpacing(0);
  auto* head = new QHBoxLayout();
  head->setContentsMargins(16, 12, 10, 4);
  auto* title = new QLabel(QStringLiteral("⚙ 설정"), this);
  title->setObjectName(QStringLiteral("drawerTitle"));
  head->addWidget(title);
  head->addStretch(1);
  auto* closeBtn = new QToolButton(this);
  closeBtn->setObjectName(QStringLiteral("drawerCloseBtn"));
  closeBtn->setText(QStringLiteral("✕"));
  closeBtn->setCursor(Qt::PointingHandCursor);
  head->addWidget(closeBtn);
  outer->addLayout(head);
  auto* tabBar = new QWidget(this);
  tabBar->setObjectName(QStringLiteral("tabBar"));
  auto* tl = new QHBoxLayout(tabBar);
  tl->setContentsMargins(14, 4, 14, 8);
  tl->setSpacing(6);
  const QString labels[3] = {QStringLiteral("메일 계정"),
                             QStringLiteral("AI (LLM)"),
                             QStringLiteral("백업 · 정리")};
  for (int i = 0; i < 3; ++i) {
    m_tabBtn[i] = new QPushButton(labels[i], tabBar);
    m_tabBtn[i]->setObjectName(QStringLiteral("tabBtn"));
    m_tabBtn[i]->setCheckable(true);
    m_tabBtn[i]->setAutoExclusive(true);
    m_tabBtn[i]->setCursor(Qt::PointingHandCursor);
    tl->addWidget(m_tabBtn[i], 1);
    connect(m_tabBtn[i], &QPushButton::clicked, this,
            [this, i]() { setTab(i); });
  }
  outer->addWidget(tabBar);
  m_stack = new QStackedWidget(this);
  auto addPage = [this](QWidget* page) {
    auto* scroll = new QScrollArea(m_stack);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(page);
    m_stack->addWidget(scroll);
  };
  addPage(buildAccountPage());
  addPage(buildLlmPage());
  addPage(buildBackupPage());
  outer->addWidget(m_stack, 1);
  auto* foot = new QHBoxLayout();
  foot->setContentsMargins(14, 8, 14, 12);
  auto* saveBtn = new QPushButton(QStringLiteral("저장"), this);
  saveBtn->setObjectName(QStringLiteral("primaryBtn"));
  saveBtn->setCursor(Qt::PointingHandCursor);
  foot->addStretch(1);
  foot->addWidget(saveBtn);
  outer->addLayout(foot);
  connect(saveBtn, &QPushButton::clicked, this, &SettingsDrawer::onSave);
  connect(closeBtn, &QToolButton::clicked, this,
          &SettingsDrawer::closeRequested);
  setTab(0);
}

QLabel* SettingsDrawer::makeLabel(const QString& text, QWidget* parent) {
  auto* l = new QLabel(text, parent);
  l->setObjectName(QStringLiteral("fieldLabel"));
  return l;
}

QLabel* SettingsDrawer::makeHint(const QString& text, QWidget* parent) {
  auto* l = new QLabel(text, parent);
  l->setObjectName(QStringLiteral("fieldHint"));
  l->setWordWrap(true);
  return l;
}

QLineEdit* SettingsDrawer::makeField(QWidget* parent,
                                     const QString& placeholder) {
  auto* e = new QLineEdit(parent);
  e->setObjectName(QStringLiteral("field"));
  e->setPlaceholderText(placeholder);
  return e;
}

void SettingsDrawer::onSave() {
  emit saveRequested(collect());
}

void SettingsDrawer::onTestAccount() {
  emit testAccountRequested(collect());
}

void SettingsDrawer::onTestLlm() {
  emit testLlmRequested(m_baseUrl->text().trimmed(), m_apiKey->text());
}

void SettingsDrawer::onFetchModels() {
  emit fetchModelsRequested(m_baseUrl->text().trimmed(), m_apiKey->text());
}

void SettingsDrawer::onChatSend() {
  if (m_chatBusy) {
    return;
  }
  const QString question = m_chatInput->text().trimmed();
  if (question.isEmpty()) {
    return;
  }
  emit chatTestRequested(question);
}

void SettingsDrawer::onKindChanged() {
  updateKindFields();
}
