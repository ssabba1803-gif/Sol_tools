#include "ui/MainWindow.h"

#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QKeyEvent>
#include <QLayout>
#include <QMimeData>
#include <QResizeEvent>
#include <QTimer>
#include <QUrl>

#include "core/ChatStore.h"
#include "net/ChatClient.h"
#include "run/RunProcess.h"
#include "session/ChatSession.h"
#include "ui/ChatView.h"
#include "ui/TitleBar.h"

// Teardown order: stop timers and in-flight work (stream reply, tool
// process) with signals disconnected, then delete session -> client ->
// store so nothing can reach an already-freed ChatStore.
MainWindow::~MainWindow() {
  if (m_activityTimer) {
    m_activityTimer->stop();
  }
  if (m_newChatTimer) {
    m_newChatTimer->stop();
  }
  if (m_run) {
    m_run->disconnect(this);
  }
  if (m_run && m_run->isRunning()) {
    m_run->stop();
  }
  if (m_session) {
    m_session->shutdown();
    delete m_session;
    m_session = nullptr;
  }
  if (m_client) {
    delete m_client;
    m_client = nullptr;
  }
  delete m_store;
  m_store = nullptr;
}

void MainWindow::changeEvent(QEvent* e) {
  if (e->type() == QEvent::WindowActivate && m_badgeOn) {
    setDoneBadge(false);
  }
  QMainWindow::changeEvent(e);
  if (e->type() == QEvent::WindowStateChange) {
    applyMaximizedState(isMaximized());
  }
}

// Maximized: no window margin and square corners (0px gap, no rounded
// corner inset); restored: the app's normal frameless look.
void MainWindow::applyMaximizedState(bool maximized) {
  QWidget* c = centralWidget();
  if (!c) {
    return;
  }
  QLayout* lay = c->layout();
  if (lay) {
    lay->setContentsMargins(0, 0, 0, 0);
    lay->activate();
  }
  c->setStyleSheet(maximized
      ? QStringLiteral("QWidget#central { border-radius: 0px; }")
      : QString());
  if (m_title) {
    m_title->setGeometry(0, 0, c->width(), 50);
    m_title->raise();
  }
}

void MainWindow::closeEvent(QCloseEvent* e) { e->accept(); }

void MainWindow::resizeEvent(QResizeEvent* e) {
  QMainWindow::resizeEvent(e);
  if (m_title && centralWidget()) {
    m_title->setGeometry(0, 0, centralWidget()->width(), 50);
    m_title->raise();
  }
}

void MainWindow::keyPressEvent(QKeyEvent* e) {
  if (e->key() == Qt::Key_Escape) {
    onStop();
    e->accept();
    return;
  }

  QMainWindow::keyPressEvent(e);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* e) {
  if (e->mimeData()->hasUrls()) {
    e->acceptProposedAction();
  }
}

void MainWindow::dropEvent(QDropEvent* e) {
  QStringList paths;
  const QList<QUrl> urls = e->mimeData()->urls();
  for (const QUrl& u : urls) {
    if (u.isLocalFile()) {
      paths.append(u.toLocalFile());
    }
  }
  onFilesDropped(paths);
}
