#include "ui/MainWindow.h"

#include <QDir>
#include <QHBoxLayout>
#include <QMenu>
#include <QVBoxLayout>
#include <QWidget>

#include "core/AppPaths.h"
#include "core/ChatStore.h"
#include "net/ChatClient.h"
#include "session/ChatSession.h"
#include "ui/AppIcon.h"
#include "ui/ChatView.h"
#include "ui/InputBar.h"
#include "ui/SettingsDrawer.h"
#include "ui/TitleBar.h"
#include "ui/WindowFrameNative.h"
#include "ui/WorkDirLabel.h"

void MainWindow::buildUi() {
  setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
  setWindowTitle(QStringLiteral("Qwen Launcher"));
  setWindowIcon(appicon::base());
  setMinimumSize(920, 600);
  resize(1280, 800);
  setAcceptDrops(true);

  auto* central = new QWidget(this);
  central->setObjectName(QStringLiteral("central"));
  setCentralWidget(central);
  auto* root = new QVBoxLayout(central);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(0);

  auto* body = new QHBoxLayout();
  body->setContentsMargins(0, 0, 0, 0);
  body->setSpacing(0);
  auto* left = new QVBoxLayout();
  left->setContentsMargins(0, 0, 0, 0);
  left->setSpacing(0);
  m_chat = new ChatView(central);
  m_input = new InputBar(central);
  left->addWidget(m_chat, 1);
  left->addWidget(m_input);
  body->addLayout(left, 1);
  m_drawer = new SettingsDrawer(central);
  m_drawer->setVisible(false);
  body->addWidget(m_drawer);
  root->addLayout(body, 1);

  // Floating overlay header: no top bar, chat starts at y = 0.
  m_title = new TitleBar(central);
  m_title->setGeometry(0, 0, central->width(), 50);
  m_title->raise();
  // Windows: native caption drag on the title row, work-area maximize, and
  // DPI-scaled 8-direction resize; buttons/work-dir pill stay HTCLIENT.
  auto* frame = new WindowFrameNative(this, {
      QStringLiteral("TitleBar") });
  connect(frame, &WindowFrameNative::maximizedChanged, this,
          &MainWindow::applyMaximizedState);
}

void MainWindow::wireSignals() {
  connect(m_title, &TitleBar::newChatClicked, this, &MainWindow::onNewChat);
  connect(m_title, &TitleBar::settingsToggled, this,
          &MainWindow::onSettingsToggled);
  connect(m_title, &TitleBar::minimizeClicked, this,
          &MainWindow::showMinimized);
  connect(m_title, &TitleBar::maximizeClicked, this, [this]() {
    if (isMaximized()) {
      showNormal();
      return;
    }
    showMaximized();
  });
  connect(m_title, &TitleBar::closeClicked, this, &MainWindow::close);
  connect(m_title, &TitleBar::workDirChangeRequested, this,
          [this](const QString& dir) {
            m_settings.workDir = dir;
            m_settings.save(m_settingsFile);
            m_title->setWorkDir(dir);
            m_drawer->setWorkDir(dir);
          });

  connect(m_input, &InputBar::sendRequested, this, &MainWindow::onSend);
  connect(m_input, &InputBar::stopRequested, this, &MainWindow::onStop);
  connect(m_input, &InputBar::attachClicked, this, &MainWindow::onAttach);
  connect(m_input, &InputBar::filesDropped, this,
          &MainWindow::onFilesDropped);
  connect(m_input, &InputBar::attachmentRemoved, this,
          &MainWindow::onAttachmentRemoved);
  wireImagePaste();
  connect(m_chat, &ChatView::runRequested, this,
          &MainWindow::onRunRequested);
  connect(m_chat, &ChatView::stopRequested, this, &MainWindow::onStop);
  connect(m_chat, &ChatView::retryRequested, this,
          &MainWindow::onRetryRequested);
  connect(m_chat, &ChatView::zoomChanged, this, [this](int px) {
    m_settings.fontPx = px;
    m_settings.save(m_settingsFile);
  });

  connect(m_drawer, &SettingsDrawer::saveRequested, this,
          &MainWindow::onSaveSettings);
  connect(m_drawer, &SettingsDrawer::testRequested, this,
          &MainWindow::onTestRequested);
  connect(m_drawer, &SettingsDrawer::fetchModelsRequested, this,
          &MainWindow::onFetchModelsRequested);
  connect(m_drawer, &SettingsDrawer::conversationOpenRequested, this,
          &MainWindow::onConversationOpen);
  connect(m_drawer, &SettingsDrawer::conversationDeleteRequested, this,
          &MainWindow::onConversationDelete);
  connect(m_drawer, &SettingsDrawer::deleteAllRequested, this,
          &MainWindow::onDeleteAllConversations);

  connect(m_client, &ChatClient::modelsFetched, this,
          &MainWindow::onModelsFetched);
  connect(m_client, &ChatClient::modelsError, this,
          &MainWindow::onModelsError);
  connect(m_client, &ChatClient::testFinished, this,
          &MainWindow::onTestFinished);

  connect(m_session, &ChatSession::userAdded, this,
          &MainWindow::onUserAdded);
  connect(m_session, &ChatSession::userDequeued, this,
          &MainWindow::onUserDequeued);
  connect(m_session, &ChatSession::assistantStarted, this,
          &MainWindow::onAssistantStarted);
  connect(m_session, &ChatSession::assistantDelta, this,
          &MainWindow::onAssistantDelta);
  connect(m_session, &ChatSession::assistantFinished, this,
          &MainWindow::onAssistantFinished);
  connect(m_session, &ChatSession::assistantError, this,
          &MainWindow::onAssistantError);
  connect(m_session, &ChatSession::busyChanged, this,
          &MainWindow::onSessionBusy);
  connect(m_session, &ChatSession::conversationLoaded, this,
          &MainWindow::onConversationLoaded);
  wireToolSignals();
}
