#include "ui/ConfirmCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

ConfirmCard::ConfirmCard(const CommandPlan& plan, QWidget* parent)
    : QFrame(parent), m_plan(plan) {
  setObjectName(QStringLiteral("confirmCard"));
  setAttribute(Qt::WA_StyledBackground, true);
  auto* lay = new QVBoxLayout(this);
  lay->setContentsMargins(12, 10, 12, 10);
  lay->setSpacing(8);

  auto* top = new QHBoxLayout();
  top->setContentsMargins(0, 0, 0, 0);
  auto* title = new QLabel(QStringLiteral("▶ 실행 확인 · make 재실행"),
                           this);
  title->setObjectName(QStringLiteral("cardTitle"));
  top->addWidget(title);
  top->addStretch(1);
  auto* badge = new QLabel(QStringLiteral("버튼 클릭 전에는 실행 안 함"),
                           this);
  badge->setObjectName(QStringLiteral("cardBadge"));
  top->addWidget(badge);
  lay->addLayout(top);

  const QString dirText =
      m_plan.remoteDir.isEmpty()
          ? QStringLiteral("작업 폴더: %1").arg(m_plan.workDir)
          : QStringLiteral("원격 폴더: %1  (경로 매핑됨)").arg(m_plan.remoteDir);
  auto* dir = new QLabel(dirText, this);
  dir->setObjectName(QStringLiteral("cardBadge"));
  dir->setTextInteractionFlags(Qt::TextSelectableByMouse);
  lay->addWidget(dir);

  auto* cmd = new QLabel(m_plan.display, this);
  cmd->setObjectName(QStringLiteral("commandBox"));
  cmd->setWordWrap(true);
  cmd->setTextFormat(Qt::PlainText);
  cmd->setTextInteractionFlags(Qt::TextSelectableByMouse);
  lay->addWidget(cmd);

  auto* row = new QHBoxLayout();
  row->setContentsMargins(0, 0, 0, 0);
  m_note = new QLabel(this);
  m_note->setObjectName(QStringLiteral("cardBadge"));
  row->addWidget(m_note);
  row->addStretch(1);
  m_cancel = new QPushButton(QStringLiteral("취소"), this);
  m_cancel->setObjectName(QStringLiteral("secondaryBtn"));
  m_run = new QPushButton(QStringLiteral("실행 ▶"), this);
  m_run->setObjectName(QStringLiteral("primaryBtn"));
  row->addWidget(m_cancel);
  row->addWidget(m_run);
  lay->addLayout(row);

  connect(m_run, &QPushButton::clicked, this, &ConfirmCard::onRun);
  connect(m_cancel, &QPushButton::clicked, this, &ConfirmCard::onCancel);
}

void ConfirmCard::onRun() {
  if (!m_run->isEnabled()) {
    return;
  }
  m_run->setEnabled(false);
  m_cancel->setEnabled(false);
  m_run->setText(QStringLiteral("실행 중…"));
  m_note->setText(QStringLiteral("승인됨 · 실행 로그는 아래에 표시됩니다"));
  emit runClicked(m_plan);
}

void ConfirmCard::onCancel() {
  m_run->setEnabled(false);
  m_cancel->setEnabled(false);
  m_note->setText(QStringLiteral("취소됨 · 아무것도 실행하지 않았습니다"));
  emit cancelClicked();
}
