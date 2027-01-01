#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

#include "ui/IconLoader.h"
#include "ui/MainWindow.h"

// Top bar: app icon, panel toggle, slim search box, filter chips, sync status
// badge and the window buttons.
void MainWindow::buildTopBar(QWidget* root) {
  m_topBar = new QWidget(root);
  m_topBar->setObjectName(QStringLiteral("topBar"));
  m_topBar->setFixedHeight(46);
  m_topBar->installEventFilter(this);
  auto* tb = new QHBoxLayout(m_topBar);
  tb->setContentsMargins(10, 6, 8, 6);
  tb->setSpacing(6);
  m_iconLabel = new QLabel(m_topBar);
  m_iconLabel->setObjectName(QStringLiteral("appIcon"));
  m_iconLabel->setPixmap(iconloader::appIcon().pixmap(22, 22));
  m_iconLabel->setFixedSize(24, 24);
  m_iconLabel->installEventFilter(this);
  tb->addWidget(m_iconLabel);
  m_sidebarToggle = new QToolButton(m_topBar);
  m_sidebarToggle->setObjectName(QStringLiteral("barBtn"));
  m_sidebarToggle->setText(QStringLiteral("‹"));
  m_sidebarToggle->setToolTip(QStringLiteral("메일함 패널 접기"));
  m_sidebarToggle->setCursor(Qt::PointingHandCursor);
  m_sidebarToggle->setFixedSize(28, 28);
  tb->addWidget(m_sidebarToggle);
  m_search = new QLineEdit(m_topBar);
  m_search->setObjectName(QStringLiteral("searchBox"));
  m_search->setPlaceholderText(
      QStringLiteral("메일 검색 — 키워드 또는 자연어 (Ctrl+F)"));
  m_search->setClearButtonEnabled(true);
  // Slim search box (v1.3): the whole top bar breathes better this way.
  m_search->setMinimumWidth(180);
  m_search->setMaximumWidth(340);
  m_search->setFixedWidth(300);
  tb->addWidget(m_search);
  auto makeChip = [this, tb](const QString& text) {
    auto* b = new QPushButton(text, m_topBar);
    b->setObjectName(QStringLiteral("chipBtn"));
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setFixedHeight(26);
    tb->addWidget(b);
    return b;
  };
  m_fromChip = makeChip(QStringLiteral("보낸사람"));
  m_toChip = makeChip(QStringLiteral("받는사람"));
  m_attachChip = makeChip(QStringLiteral("첨부"));
  m_unreadChip = makeChip(QStringLiteral("안 읽음"));
  m_flaggedChip = makeChip(QStringLiteral("고정"));
  tb->addSpacing(4);
  m_statusBadge = new QLabel(m_topBar);
  m_statusBadge->setObjectName(QStringLiteral("statusBadge"));
  m_statusBadge->hide();
  tb->addWidget(m_statusBadge);
  tb->addStretch(1);
  m_aiBtn = new QToolButton(m_topBar);
  m_aiBtn->setObjectName(QStringLiteral("barBtn"));
  m_aiBtn->setText(QStringLiteral("AI"));
  m_aiBtn->setToolTip(QStringLiteral("AI 채팅 (요약·검색·명령)"));
  m_aiBtn->setCheckable(true);
  m_aiBtn->setCursor(Qt::PointingHandCursor);
  m_aiBtn->setFixedHeight(28);
  tb->addWidget(m_aiBtn);
  m_settingsBtn = new QToolButton(m_topBar);
  m_settingsBtn->setObjectName(QStringLiteral("barBtn"));
  m_settingsBtn->setText(QStringLiteral("⚙"));
  m_settingsBtn->setToolTip(QStringLiteral("설정"));
  m_settingsBtn->setCursor(Qt::PointingHandCursor);
  m_settingsBtn->setFixedSize(28, 28);
  tb->addWidget(m_settingsBtn);
  auto makeWinBtn = [this, tb](const QString& text, const QString& obj) {
    auto* b = new QToolButton(m_topBar);
    b->setObjectName(obj);
    b->setText(text);
    b->setCursor(Qt::PointingHandCursor);
    tb->addWidget(b);
    return b;
  };
  m_minBtn = makeWinBtn(QStringLiteral("─"), QStringLiteral("winBtn"));
  m_maxBtn = makeWinBtn(QStringLiteral("□"), QStringLiteral("winBtn"));
  m_closeBtn = makeWinBtn(QStringLiteral("×"), QStringLiteral("closeWinBtn"));

}
