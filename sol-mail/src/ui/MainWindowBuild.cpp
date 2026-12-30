#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QToolButton>
#include <QVBoxLayout>

#include "ui/FolderSidebar.h"
#include "ui/IconLoader.h"
#include "ui/MailListView.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

void MainWindow::buildUi() {
  auto* root = new QWidget(this);
  root->setObjectName(QStringLiteral("root"));
  auto* outer = new QVBoxLayout(root);
  outer->setContentsMargins(0, 0, 0, 0);
  outer->setSpacing(0);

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
  m_search->setMinimumWidth(240);
  tb->addWidget(m_search, 1);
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
  tb->addSpacing(4);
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
  outer->addWidget(m_topBar);

  m_pwBanner = new QFrame(root);
  m_pwBanner->setObjectName(QStringLiteral("pwBanner"));
  auto* bl = new QHBoxLayout(m_pwBanner);
  bl->setContentsMargins(12, 2, 12, 2);
  m_pwBannerBtn = new QPushButton(QStringLiteral("🔑 비밀번호 변경 필요"),
                                  m_pwBanner);
  m_pwBannerBtn->setObjectName(QStringLiteral("pwBannerBtn"));
  m_pwBannerBtn->setCursor(Qt::PointingHandCursor);
  bl->addWidget(m_pwBannerBtn, 1);
  m_pwBanner->hide();
  outer->addWidget(m_pwBanner);

  m_body = new QWidget(root);
  m_body->setObjectName(QStringLiteral("body"));
  auto* body = new QHBoxLayout(m_body);
  body->setContentsMargins(0, 0, 0, 0);
  body->setSpacing(0);
  m_sidebar = new FolderSidebar(m_body);
  body->addWidget(m_sidebar);

  m_listPane = new QWidget(m_body);
  m_listPane->setObjectName(QStringLiteral("listPane"));
  m_listPane->setFixedWidth(372);
  auto* lv = new QVBoxLayout(m_listPane);
  lv->setContentsMargins(8, 8, 8, 6);
  lv->setSpacing(6);
  auto* modeRow = new QHBoxLayout();
  modeRow->setSpacing(4);
  auto makeSeg = [this, modeRow](const QString& t) {
    auto* b = new QPushButton(t, m_listPane);
    b->setObjectName(QStringLiteral("segmentBtn"));
    b->setCheckable(true);
    b->setAutoExclusive(true);
    b->setCursor(Qt::PointingHandCursor);
    modeRow->addWidget(b);
    return b;
  };
  m_modeDateBtn = makeSeg(QStringLiteral("날짜별"));
  m_modeSenderBtn = makeSeg(QStringLiteral("보낸사람별"));
  m_modeAiBtn = makeSeg(QStringLiteral("AI 추천별"));
  modeRow->addStretch(1);
  m_countLabel = new QLabel(QStringLiteral("0통"), m_listPane);
  m_countLabel->setObjectName(QStringLiteral("countLabel"));
  modeRow->addWidget(m_countLabel);
  lv->addLayout(modeRow);
  m_cleanupBanner = new QPushButton(m_listPane);
  m_cleanupBanner->setObjectName(QStringLiteral("cleanupBanner"));
  m_cleanupBanner->setCursor(Qt::PointingHandCursor);
  m_cleanupBanner->hide();
  lv->addWidget(m_cleanupBanner);
  m_list = new MailListView(m_listPane);
  lv->addWidget(m_list, 1);
  body->addWidget(m_listPane);

  m_preview = new MailPreview(m_body);
  m_preview->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  body->addWidget(m_preview, 1);

  m_drawer = new SettingsDrawer(m_body);
  m_drawer->hide();
  body->addWidget(m_drawer);
  outer->addWidget(m_body, 1);
  setCentralWidget(root);
}
