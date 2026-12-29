#include "ui/RunCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QVBoxLayout>

RunCard::RunCard(const QString& title, const QString& subtitle,
                 QWidget* parent)
    : QFrame(parent) {
  setObjectName(QStringLiteral("runCard"));
  setAttribute(Qt::WA_StyledBackground, true);
  auto* lay = new QVBoxLayout(this);
  lay->setContentsMargins(12, 8, 12, 9);
  lay->setSpacing(8);

  auto* top = new QHBoxLayout();
  top->setContentsMargins(0, 0, 0, 0);
  auto* t = new QLabel(QStringLiteral("▶ ") + title, this);
  t->setObjectName(QStringLiteral("cardTitle"));
  top->addWidget(t);
  top->addStretch(1);
  m_status = new QLabel(QStringLiteral("● 실행 중…"), this);
  m_status->setObjectName(QStringLiteral("runStatus"));
  m_status->setStyleSheet(QStringLiteral("color:#A78BFA;"));
  top->addWidget(m_status);
  lay->addLayout(top);

  auto* sub = new QLabel(subtitle, this);
  sub->setObjectName(QStringLiteral("commandBox"));
  sub->setWordWrap(true);
  sub->setTextFormat(Qt::PlainText);
  sub->setTextInteractionFlags(Qt::TextSelectableByMouse);
  lay->addWidget(sub);

  m_log = new QPlainTextEdit(this);
  m_log->setObjectName(QStringLiteral("logText"));
  m_log->setReadOnly(true);
  m_log->setLineWrapMode(QPlainTextEdit::WidgetWidth);
  m_log->setFixedHeight(150);
  m_log->setPlaceholderText(QStringLiteral("(출력 대기 중)"));
  lay->addWidget(m_log);
}

void RunCard::appendOutput(const QString& chunk) {
  m_text += chunk;
  m_log->moveCursor(QTextCursor::End);
  m_log->insertPlainText(chunk);
  m_log->ensureCursorVisible();
}

void RunCard::finish(int exitCode, bool aborted) {
  if (aborted) {
    m_status->setText(QStringLiteral("● 중단됨"));
    m_status->setStyleSheet(QStringLiteral("color:#8A8A9A;"));
    return;
  }
  if (exitCode == 0) {
    m_status->setText(QStringLiteral("● 완료 (exit 0)"));
    m_status->setStyleSheet(QStringLiteral("color:#4ADE80;"));
    return;
  }
  m_status->setText(QStringLiteral("● 실패 (exit %1)").arg(exitCode));
  m_status->setStyleSheet(QStringLiteral("color:#F87171;"));
}
