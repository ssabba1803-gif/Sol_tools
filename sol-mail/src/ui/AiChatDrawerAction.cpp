#include "ui/AiChatDrawer.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

// Confirmation card: the AI only proposes; nothing runs until [실행] is
// pressed, and the allowlist was already enforced in core/AiChatAction.
void AiChatDrawer::buildActionCard(QVBoxLayout* v) {
  m_card = new QFrame(this);
  m_card->setObjectName(QStringLiteral("aiActionCard"));
  m_card->hide();
  auto* cv = new QVBoxLayout(m_card);
  cv->setContentsMargins(10, 8, 10, 8);
  cv->setSpacing(6);
  m_actionText = new QLabel(m_card);
  m_actionText->setObjectName(QStringLiteral("aiActionText"));
  m_actionText->setWordWrap(true);
  cv->addWidget(m_actionText);
  m_actionHint = new QLabel(
      QStringLiteral("실행 전 확인 — [실행]을 눌러야만 적용됩니다."), m_card);
  m_actionHint->setObjectName(QStringLiteral("aiActionHint"));
  m_actionHint->setWordWrap(true);
  cv->addWidget(m_actionHint);
  auto* btns = new QHBoxLayout();
  btns->setSpacing(6);
  btns->addStretch(1);
  m_cancelBtn = new QPushButton(QStringLiteral("취소"), m_card);
  m_cancelBtn->setObjectName(QStringLiteral("secondaryBtn"));
  m_cancelBtn->setCursor(Qt::PointingHandCursor);
  btns->addWidget(m_cancelBtn);
  m_runBtn = new QPushButton(QStringLiteral("실행"), m_card);
  m_runBtn->setObjectName(QStringLiteral("primaryBtn"));
  m_runBtn->setCursor(Qt::PointingHandCursor);
  btns->addWidget(m_runBtn);
  cv->addLayout(btns);
  v->addWidget(m_card);
}

void AiChatDrawer::presentAction(const AiChatAction& action) {
  if (!action.valid || !action.allowed) {
    appendSystem(QStringLiteral("⛔ ") + action.blockReason);
    return;
  }
  m_action = action;
  if (aichat::isMailAction(action.name)) {
    // Pin the mail IDs captured when the question was sent: [실행] must act on
    // the same mails the card describes even if the selection changed while
    // waiting for the reply or after the card appeared.
    m_action.targetIds = m_ask.valid ? m_ask.ids : m_targetIds;
  }
  QStringList lines;
  lines << QStringLiteral("제안된 명령 — ") + action.confirmText;
  const QString target = cardTarget(action.name, action.arg);
  if (!target.isEmpty()) {
    lines << QStringLiteral("대상: ") + target;
  }
  const QString change = cardChange(action.name, action.arg);
  if (!change.isEmpty()) {
    lines << QStringLiteral("변경: ") + change;
  }
  const QString scope = aichat::scopeNote(action.name);
  if (!scope.isEmpty()) {
    lines << QStringLiteral("적용 범위: ") + scope;
  }
  m_actionText->setText(lines.join(QLatin1Char('\n')));
  m_actionHint->setText(QStringLiteral(
      "실행 전 확인 — [실행]을 눌러야만 적용됩니다. 자동 발송·삭제 없음."));
  m_card->show();
}

void AiChatDrawer::hideCard() {
  m_action = AiChatAction();
  if (m_card) {
    m_card->hide();
  }
}

void AiChatDrawer::onRun() {
  if (!m_action.valid || !m_action.allowed) {
    appendSystem(QStringLiteral("실행할 수 없는 명령입니다."));
    hideCard();
    return;
  }
  const AiChatAction a = m_action;
  hideCard();
  setBusy(true);
  emit actionConfirmed(a);
}

void AiChatDrawer::onCancel() {
  const QString name = m_action.name;
  hideCard();
  appendSystem(QStringLiteral("명령을 취소했습니다."));
  emit actionCanceled(name);
}

void AiChatDrawer::finishAction(const QString& message) {
  if (!message.trimmed().isEmpty()) {
    appendSystem(message);
  }
  setBusy(false);
}
