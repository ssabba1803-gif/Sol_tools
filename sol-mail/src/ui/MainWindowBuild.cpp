#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QSplitter>
#include <QToolButton>
#include <QVBoxLayout>

#include "ui/AiChatDrawer.h"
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

  buildTopBar(root);
  outer->addWidget(m_topBar);

  m_body = new QWidget(root);
  m_body->setObjectName(QStringLiteral("body"));
  auto* body = new QHBoxLayout(m_body);
  body->setContentsMargins(0, 0, 0, 0);
  body->setSpacing(0);

  // Sidebar | mail list | preview, all drag-resizable from the seams.
  m_splitter = new QSplitter(Qt::Horizontal, m_body);
  m_splitter->setObjectName(QStringLiteral("mainSplitter"));
  m_splitter->setChildrenCollapsible(false);
  m_splitter->setHandleWidth(6);
  m_sidebar = new FolderSidebar(m_splitter);
  m_sidebar->setMinimumWidth(150);
  m_sidebar->setMaximumWidth(360);
  m_splitter->addWidget(m_sidebar);

  m_listPane = new QWidget(m_splitter);
  m_listPane->setObjectName(QStringLiteral("listPane"));
  m_listPane->setMinimumWidth(250);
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
  m_splitter->addWidget(m_listPane);

  m_preview = new MailPreview(m_splitter);
  m_preview->setMinimumWidth(360);
  m_preview->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  m_splitter->addWidget(m_preview);
  m_splitter->setStretchFactor(0, 0);
  m_splitter->setStretchFactor(1, 0);
  m_splitter->setStretchFactor(2, 1);
  body->addWidget(m_splitter, 1);

  m_drawer = new SettingsDrawer(m_body);
  m_drawer->hide();
  body->addWidget(m_drawer);
  m_aiChat = new AiChatDrawer(m_body);
  m_aiChat->hide();
  body->addWidget(m_aiChat);
  outer->addWidget(m_body, 1);
  setCentralWidget(root);
}
