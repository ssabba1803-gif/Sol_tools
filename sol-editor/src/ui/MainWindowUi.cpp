#include "MainWindow.h"

#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QSplitter>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "DiffView.h"
#include "FileTree.h"
#include "GlobalSearchPanel.h"
#include "QuickOpenPanel.h"
#include "ShortcutsPanel.h"
#include "TabBar.h"
#include "TitleBar.h"
#include "TitleCapsule.h"
#include "WindowDragStrip.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

void MainWindow::buildUi()
{
    auto* outer = new QWidget(this);
    auto* outerLay = new QVBoxLayout(outer);
    outerLay->setContentsMargins(8, 8, 8, 8);
    m_frame = new QFrame(outer);
    m_frame->setObjectName(QStringLiteral("windowFrame"));
    auto* shadow = new QGraphicsDropShadowEffect(m_frame);
    shadow->setBlurRadius(24);
    shadow->setOffset(0, 2);
    shadow->setColor(QColor(0, 0, 0, 150));
    m_frame->setGraphicsEffect(shadow);
    outerLay->addWidget(m_frame);
    setCentralWidget(outer);

    auto* root = new QVBoxLayout(m_frame);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_titleBar = new TitleBar(m_frame);
    root->addWidget(m_titleBar);
    m_tabBar = new TabBar(m_titleBar);
    m_titleBar->addTabBar(m_tabBar);
    m_titleBar->hide();
    connect(m_titleBar, &TitleBar::maximizeRequested, this,
            &MainWindow::onToggleMaximize);
    connect(m_tabBar, &QTabBar::currentChanged, this,
            &MainWindow::onTabCurrentChanged);
    connect(m_tabBar, &TabBar::closeClicked, this,
            &MainWindow::onTabCloseRequested);
    m_capsule = new TitleCapsule(m_frame);
    auto* capsule = static_cast<TitleCapsule*>(m_capsule);
    connect(capsule, &TitleCapsule::menuRequested, this,
            &MainWindow::showMainMenu);
    connect(capsule, &TitleCapsule::minimizeRequested, this,
            &QWidget::showMinimized);
    connect(capsule, &TitleCapsule::maximizeRequested, this,
            &MainWindow::onToggleMaximize);
    connect(capsule, &TitleCapsule::closeRequested, this, &QWidget::close);
    m_dragStrip = new WindowDragStrip(m_frame);
    connect(static_cast<WindowDragStrip*>(m_dragStrip),
            &WindowDragStrip::maximizeToggleRequested, this,
            &MainWindow::onToggleMaximize);

    m_splitter = new QSplitter(Qt::Horizontal, m_frame);
    m_splitter->setHandleWidth(3);
    m_splitter->setChildrenCollapsible(false);
    m_sideBar = new QWidget(m_splitter);
    m_sideBar->setObjectName(QStringLiteral("sideBar"));
    m_sideBar->setMinimumWidth(140);
    auto* sideLay = new QVBoxLayout(m_sideBar);
    sideLay->setContentsMargins(0, 0, 0, 0);
    sideLay->setSpacing(0);
    m_folderLabel = new QLabel(QStringLiteral("폴더를 여세요"), m_sideBar);
    m_folderLabel->setObjectName(QStringLiteral("folderLabel"));
    sideLay->addWidget(m_folderLabel);
    m_tree = new FileTree(m_sideBar);
    sideLay->addWidget(m_tree, 1);
    connect(m_tree, &FileTree::fileActivated, this,
            &MainWindow::onTreeFileActivated);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QWidget::customContextMenuRequested, this,
            &MainWindow::onTreeContextMenu);
    m_sideBar->hide();

    m_bodyStack = new QStackedWidget(m_splitter);
    m_welcome = createWelcome();
    m_tabPages = new QStackedWidget(m_bodyStack);
    m_bodyStack->addWidget(m_welcome);
    m_bodyStack->addWidget(m_tabPages);
    m_splitter->addWidget(m_sideBar);
    m_splitter->addWidget(m_bodyStack);
    m_splitter->setStretchFactor(1, 1);
    m_splitter->setSizes({ 210, 1000 });
    root->addWidget(m_splitter, 1);

    m_toast = new QLabel(m_frame);
    m_toast->setObjectName(QStringLiteral("toast"));
    m_toast->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_toast->hide();

    m_shortcutsPanel = new ShortcutsPanel(m_frame);
    m_shortcutsPanel->hide();
    connect(m_shortcutsPanel, &ShortcutsPanel::changed, this,
            &MainWindow::onShortcutsChanged);
    m_searchPanel = new GlobalSearchPanel(m_frame);
    connect(m_searchPanel, &GlobalSearchPanel::jumpRequested, this,
            &MainWindow::onJumpRequested);
    connect(m_searchPanel, &GlobalSearchPanel::replaceRequested, this,
            &MainWindow::onReplaceRequested);
    m_diffView = new DiffView(m_frame);
    m_bodyStack->addWidget(m_diffView);
    connect(m_diffView, &DiffView::closed, this, &MainWindow::closeDiff);
    m_quickOpen = new QuickOpenPanel(m_frame);
    connect(m_quickOpen, &QuickOpenPanel::fileChosen, this,
            [this](const QString& path) { openFileAsync(path); });
    connect(m_quickOpen, &QuickOpenPanel::closed, this, [this] {
        CodeView* v = currentView();
        if (v) {
            v->editor()->setFocus();
        }
    });
}

void MainWindow::positionOverlays()
{
    if (!m_frame) {
        return;
    }
    if (m_capsule) {
        m_capsule->adjustSize();
        const int x = qMax(0, m_frame->width() - m_capsule->width() - 8);
        m_capsule->move(x, 5);
        m_capsule->raise();
    }
    if (m_dragStrip) {
        const int cw = m_capsule ? m_capsule->width() + 22 : 0;
        m_dragStrip->setGeometry(0, 0, qMax(0, m_frame->width() - cw), 6);
        m_dragStrip->raise();
    }
}

void MainWindow::updateTitleRow()
{
    if (m_titleBar) {
        m_titleBar->setVisible(tabCount() > 0);
    }
    positionOverlays();
}
