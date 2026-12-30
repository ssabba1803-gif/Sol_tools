#include "ui/TitleBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QStyle>
#include <QToolButton>

#include "ui/WorkDirLabel.h"

namespace {

QToolButton* makeButton(const QString& text, const QString& name,
                        const QString& tip, QWidget* parent) {
  auto* b = new QToolButton(parent);
  b->setText(text);
  b->setObjectName(name);
  b->setToolTip(tip);
  b->setCursor(Qt::PointingHandCursor);
  b->setFocusPolicy(Qt::NoFocus);
  return b;
}

QFrame* makePill(QWidget* parent) {
  auto* pill = new QFrame(parent);
  pill->setObjectName(QStringLiteral("floatPill"));
  pill->setAttribute(Qt::WA_StyledBackground, true);
  auto* lay = new QHBoxLayout(pill);
  lay->setContentsMargins(4, 2, 4, 2);
  lay->setSpacing(0);
  return pill;
}

}  // namespace

TitleBar::TitleBar(QWidget* parent) : QFrame(parent) {
  setObjectName(QStringLiteral("TitleBar"));
  setAttribute(Qt::WA_StyledBackground, true);
  auto* lay = new QHBoxLayout(this);
  lay->setContentsMargins(10, 9, 10, 0);
  lay->setSpacing(6);

  QFrame* leftPill = makePill(this);
  auto* leftLay = static_cast<QHBoxLayout*>(leftPill->layout());
  auto* plus = makeButton(QStringLiteral("✎"), QStringLiteral("floatBtn"),
                          QStringLiteral("새 대화 시작 (지금 대화를 비우고 새로 시작)"),
                          leftPill);
  m_gear = makeButton(QStringLiteral("⚙"), QStringLiteral("floatBtn"),
                      QStringLiteral("모델·프롬프트 설정"), leftPill);
  m_gear->setCheckable(true);
  leftLay->addWidget(plus);
  leftLay->addWidget(m_gear);
  lay->addWidget(leftPill);

  m_workDir = new WorkDirButton(this);
  lay->addWidget(m_workDir);
  connect(m_workDir, &WorkDirButton::workDirChangeRequested, this,
          &TitleBar::workDirChangeRequested);

  m_status = new QLabel(this);
  m_status->setObjectName(QStringLiteral("statusBadge"));
  m_status->setVisible(false);
  lay->addWidget(m_status);
  m_hint = new QLabel(this);
  m_hint->setObjectName(QStringLiteral("setupHint"));
  m_hint->setText(
      QStringLiteral("처음이면 ⚙에서 Base URL을 입력하세요"));
  m_hint->setVisible(false);
  lay->addWidget(m_hint);
  lay->addStretch(1);

  QFrame* rightPill = makePill(this);
  auto* rightLay = static_cast<QHBoxLayout*>(rightPill->layout());
  auto* minBtn = makeButton(QStringLiteral("─"),
                            QStringLiteral("floatBtn"),
                            QStringLiteral("최소화"), rightPill);
  auto* maxBtn = makeButton(QStringLiteral("□"),
                            QStringLiteral("floatBtn"),
                            QStringLiteral("최대화"), rightPill);
  auto* closeBtn = makeButton(QStringLiteral("×"),
                              QStringLiteral("floatCloseBtn"),
                              QStringLiteral("닫기"), rightPill);
  rightLay->addWidget(minBtn);
  rightLay->addWidget(maxBtn);
  rightLay->addWidget(closeBtn);
  lay->addWidget(rightPill);

  connect(plus, &QToolButton::clicked, this, &TitleBar::newChatClicked);
  connect(m_gear, &QToolButton::toggled, this, &TitleBar::settingsToggled);
  connect(minBtn, &QToolButton::clicked, this, &TitleBar::minimizeClicked);
  connect(maxBtn, &QToolButton::clicked, this, &TitleBar::maximizeClicked);
  connect(closeBtn, &QToolButton::clicked, this, &TitleBar::closeClicked);
}

void TitleBar::setWorkDir(const QString& path) {
  m_workDir->setWorkDir(path);
}

void TitleBar::setConnectionState(int state) {
  m_connState = state;
  const bool connected = m_connState == Connected;
  const bool offline = m_connState == Offline;
  m_status->setVisible(!connected && !offline);
  m_hint->setVisible(offline);
  if (connected || offline) {
    return;
  }
  m_status->setProperty("state", m_connState);
  m_status->setText(QStringLiteral("● 연결 실패"));
  m_status->style()->unpolish(m_status);
  m_status->style()->polish(m_status);
}

void TitleBar::setModel(const QString& modelId) {
  m_modelId = modelId;
  m_gear->setToolTip(
      QStringLiteral("모델·프롬프트 설정 · %1").arg(modelId));
}

void TitleBar::mousePressEvent(QMouseEvent* e) {
  if (e->button() == Qt::LeftButton) {
    m_dragOffset = e->globalPosition().toPoint() -
                   window()->frameGeometry().topLeft();
    e->accept();
    return;
  }
  QFrame::mousePressEvent(e);
}

void TitleBar::mouseMoveEvent(QMouseEvent* e) {
  if ((e->buttons() & Qt::LeftButton) && !window()->isMaximized()) {
    window()->move(e->globalPosition().toPoint() - m_dragOffset);
    e->accept();
    return;
  }
  QFrame::mouseMoveEvent(e);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent* e) {
  Q_UNUSED(e);
  emit maximizeClicked();
}
