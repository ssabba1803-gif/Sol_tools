#include "ui/MainWindow.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QKeyEvent>
#include <QMimeData>
#include <QResizeEvent>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QUrl>

#include "core/AppPaths.h"
#include "core/ChatStore.h"
#include "core/NotifyPolicy.h"
#include "net/ChatClient.h"
#include "run/RunProcess.h"
#include "session/ChatSession.h"
#include "ui/AppIcon.h"
#include "ui/ChatView.h"
#include "ui/InputBar.h"
#include "ui/SettingsDrawer.h"
#include "ui/TitleBar.h"

MainWindow::MainWindow(const QString& dataDirOverride, QWidget* parent)
    : QMainWindow(parent) {
  m_dataDir = dataDirOverride.isEmpty() ? qwen::dataDir()
                                        : dataDirOverride;
  QDir().mkpath(m_dataDir);
  m_settingsFile = QDir(m_dataDir).filePath(QStringLiteral("settings.ini"));
  m_settings = AppSettings::load(m_settingsFile);
  m_store = new ChatStore(QDir(m_dataDir).filePath(QStringLiteral("chats")));
  m_client = new ChatClient(this);
  m_session = new ChatSession(m_client, m_store, this);
  m_session->setSettings(&m_settings);
  buildUi();
  wireSignals();
  m_newChatTimer = new QTimer(this);
  m_newChatTimer->setSingleShot(true);
  connect(m_newChatTimer, &QTimer::timeout, this,
          [this]() { m_newChatArmed = false; });
  m_activityTimer = new QTimer(this);
  m_activityTimer->setInterval(200);
  connect(m_activityTimer, &QTimer::timeout, this,
          &MainWindow::updateActivity);
  applySettings(m_settings);
  m_chat->setFontPx(m_settings.fontPx);
  m_drawer->load(m_settings);
  updateConnState();
  refreshConversations();
}

void MainWindow::applySettings(const AppSettings& s) {
  m_settings = s;
  m_title->setModel(m_settings.modelId);
  m_title->setWorkDir(m_settings.workDir);
  m_client->setNetworkOptions(m_settings.bypassProxy,
                              m_settings.allowSelfSigned);
  updateConnState();
}

void MainWindow::showDrawer(bool on) {
  m_drawer->setVisible(on);
  if (on) {
    refreshConversations();
  }
}

void MainWindow::setDoneBadge(bool on) {
  if (m_badgeOn == on) {
    return;
  }
  m_badgeOn = on;
  const QIcon icon = on ? appicon::badge() : appicon::base();
  setWindowIcon(icon);
  setWindowTitle(on ? QStringLiteral("● Qwen Launcher — 답변 완료")
                    : QStringLiteral("Qwen Launcher"));
  if (m_tray) {
    m_tray->setIcon(icon);
  }
  emit badgeChanged(on);
}

void MainWindow::updateBusy() {
  const bool running = m_run && m_run->isRunning();
  m_input->setBusy(m_session->isStreaming() || running);
}

void MainWindow::updateConnState() {
  if (m_settings.baseUrl.trimmed().isEmpty()) {
    m_title->setConnectionState(TitleBar::Offline);
    return;
  }
  m_title->setConnectionState(m_connFailed ? TitleBar::Failed
                                           : TitleBar::Connected);
}

void MainWindow::updateActivity() {
  const bool running = m_run && m_run->isRunning();
  const bool streaming = m_session->isStreaming();
  QString s;
  if (streaming && m_session->isToolRunning()) {
    s = QStringLiteral("도구 실행 중…");
  }
  if (streaming && !m_gotFirstToken && !m_session->isToolRunning()) {
    s = QStringLiteral("생각 중…");
  }
  if (!streaming && running) {
    s = QStringLiteral("make 실행 중…");
  }
  if (!streaming && !running && m_session->queueSize() > 0) {
    s = QStringLiteral("생각 중…");
  }
  const int q = m_session->queueSize();
  if (!s.isEmpty() && q > 0) {
    s += QStringLiteral(" · 대기 %1건").arg(q);
  }
  m_chat->showTypingStatus(s);
}

void MainWindow::onSessionBusy(bool) {
  updateBusy();
  updateActivity();
}

void MainWindow::onStop() {
  if (m_run && m_run->isRunning()) {
    m_run->stop();
    return;
  }
  m_session->stop();
}

void MainWindow::onRetryRequested(int viewId) {
  Q_UNUSED(viewId);
  if (m_session->isStreaming()) {
    return;
  }
  const Conversation& c = m_session->conversation();
  if (c.messages.isEmpty()) {
    return;
  }
  const ChatMessage& last = c.messages.last();
  if (last.role != QLatin1String("user")) {
    return;
  }
  m_session->send(last.text.left(34), last.text, {});
}
