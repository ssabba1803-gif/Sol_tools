#include "ui/ToolCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

ToolCard::ToolCard(int toolId, const QString& summary, const QString& detail,
                   bool confirmNeeded, QWidget* parent)
    : QFrame(parent), m_toolId(toolId), m_detail(detail) {
  setObjectName(QStringLiteral("toolCard"));
  setAttribute(Qt::WA_StyledBackground, true);
  auto* lay = new QVBoxLayout(this);
  lay->setContentsMargins(12, 6, 12, 7);
  lay->setSpacing(6);

  auto* top = new QHBoxLayout();
  top->setContentsMargins(0, 0, 0, 0);
  top->setSpacing(6);
  m_toggle = new QToolButton(this);
  m_toggle->setObjectName(QStringLiteral("toolToggle"));
  m_toggle->setText(QStringLiteral("▸"));
  m_toggle->setToolTip(QStringLiteral("로그 접기/펼치기"));
  m_toggle->setCursor(Qt::PointingHandCursor);
  m_toggle->setFocusPolicy(Qt::NoFocus);
  top->addWidget(m_toggle);
  auto* title = new QLabel(QStringLiteral("🔧 ") + summary, this);
  title->setObjectName(QStringLiteral("cardTitle"));
  top->addWidget(title);
  top->addStretch(1);
  m_status = new QLabel(confirmNeeded ? QStringLiteral("● 실행 대기")
                                      : QStringLiteral("● 실행 중…"),
                        this);
  m_status->setObjectName(QStringLiteral("runStatus"));
  m_status->setStyleSheet(QStringLiteral("color:#A78BFA;"));
  top->addWidget(m_status);
  lay->addLayout(top);

  m_log = new QPlainTextEdit(this);
  m_log->setObjectName(QStringLiteral("logText"));
  m_log->setReadOnly(true);
  m_log->setLineWrapMode(QPlainTextEdit::WidgetWidth);
  m_log->setFixedHeight(130);
  m_log->setPlainText(detail);
  lay->addWidget(m_log);

  auto* row = new QHBoxLayout();
  row->setContentsMargins(0, 0, 0, 0);
  row->setSpacing(6);
  m_files = new QLabel(this);
  m_files->setObjectName(QStringLiteral("cardBadge"));
  row->addWidget(m_files);
  row->addStretch(1);
  m_undo = new QPushButton(QStringLiteral("↩ 되돌리기"), this);
  m_undo->setObjectName(QStringLiteral("secondaryBtn"));
  m_undo->setVisible(false);
  m_run = new QPushButton(QStringLiteral("실행 ▶"), this);
  m_run->setObjectName(QStringLiteral("primaryBtn"));
  m_cancel = new QPushButton(QStringLiteral("취소"), this);
  m_cancel->setObjectName(QStringLiteral("secondaryBtn"));
  m_run->setVisible(confirmNeeded);
  m_cancel->setVisible(confirmNeeded);
  row->addWidget(m_cancel);
  row->addWidget(m_run);
  row->addWidget(m_undo);
  lay->addLayout(row);
  m_waiting = confirmNeeded;
  setExpanded(confirmNeeded);

  connect(m_toggle, &QToolButton::clicked, this, &ToolCard::toggleBody);
  connect(m_run, &QPushButton::clicked, this, &ToolCard::onRun);
  connect(m_cancel, &QPushButton::clicked, this, &ToolCard::onCancel);
  connect(m_undo, &QPushButton::clicked, this, &ToolCard::onUndo);
}

void ToolCard::setExpanded(bool on) {
  m_expanded = on;
  m_log->setVisible(on);
  m_toggle->setText(on ? QStringLiteral("▾") : QStringLiteral("▸"));
}

void ToolCard::toggleBody() { setExpanded(!m_expanded); }

void ToolCard::setRunning() {
  m_waiting = false;
  m_run->setEnabled(false);
  m_cancel->setEnabled(false);
  m_status->setText(QStringLiteral("● 실행 중…"));
  m_status->setStyleSheet(QStringLiteral("color:#A78BFA;"));
}

void ToolCard::onRun() {
  if (!m_waiting) {
    return;
  }
  setRunning();
  emit runClicked(m_toolId);
}

void ToolCard::onCancel() {
  if (!m_waiting) {
    return;
  }
  setDecided(QStringLiteral("취소됨"));
  emit cancelClicked(m_toolId);
}

void ToolCard::onUndo() {
  if (!m_undo->isEnabled()) {
    return;
  }
  m_undo->setEnabled(false);
  emit undoClicked(m_toolId);
}
