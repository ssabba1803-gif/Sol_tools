#include <QCloseEvent>
#include <QLayout>
#include <QPushButton>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>

#include "ui/AiChatDrawer.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

void MainWindow::showDrawer(bool on) {
  if (on && m_aiChat && m_aiChat->isVisible()) {
    showAiChat(false);
  }
  m_drawer->setVisible(on);
  if (on) {
    loadSettingsIntoDrawer();
    m_drawer->raise();
  }
}

void MainWindow::setListMode(ListMode mode) {
  m_listMode = mode;
  m_settings.listMode = listModeKey(mode);
  m_settings.save(apppaths::settingsPath());
  updateListModeButtons();
  reloadList();
}

void MainWindow::updateListModeButtons() {
  m_modeDateBtn->setChecked(m_listMode == ListMode::ByDate);
  m_modeSenderBtn->setChecked(m_listMode == ListMode::BySender);
  m_modeAiBtn->setChecked(m_listMode == ListMode::ByPriority);
}

void MainWindow::setSidebarOpen(bool open) {
  m_settings.sidebarOpen = open;
  m_settings.save(apppaths::settingsPath());
  applySidebarOpen();
}

void MainWindow::applySidebarOpen() {
  const bool open = m_settings.sidebarOpen;
  m_sidebar->setVisible(open);
  m_sidebarToggle->setText(open ? QStringLiteral("‹") : QStringLiteral("›"));
  m_sidebarToggle->setToolTip(open ? QStringLiteral("메일함 패널 접기")
                                   : QStringLiteral("메일함 패널 펼치기"));
  applySplitterState();
}

void MainWindow::applySplitterState() {
  if (!m_splitter) {
    return;
  }
  const int total = qMax(m_splitter->width(), width());
  const int srv = m_settings.sidebarOpen
                      ? qBound(150, m_settings.sidebarWidth, 360)
                      : 0;
  const int list = qBound(250, m_settings.listWidth, 620);
  QList<int> sizes;
  sizes << srv << list << qMax(360, total - srv - list);
  m_splitter->setSizes(sizes);
}

void MainWindow::saveSplitterState() {
  if (!m_splitter || !m_sidebar->isVisible()) {
    return;
  }
  const QList<int> sizes = m_splitter->sizes();
  if (sizes.size() < 2 || sizes.at(0) <= 0 || sizes.at(1) <= 0) {
    return;
  }
  m_settings.sidebarWidth = sizes.at(0);
  m_settings.listWidth = sizes.at(1);
  m_settings.save(apppaths::settingsPath());
}

void MainWindow::onSidebarToggled(bool open) {
  setSidebarOpen(open);
}

void MainWindow::onWinMaximize() {
  if (isMaximized()) {
    showNormal();
    return;
  }
  showMaximized();
}

// Maximized: no window margin and square corners (0px gap); restored: the
// app's normal frameless look.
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
      ? QStringLiteral("QWidget#root { border-radius: 0px; }")
      : QString());
}

void MainWindow::onWinMinimize() {
  showMinimized();
}

void MainWindow::onWinClose() {
  close();
}

void MainWindow::closeEvent(QCloseEvent* e) {
  if (m_busy) {
    e->ignore();
    return;
  }
  saveSplitterState();
  QMainWindow::closeEvent(e);
}

void MainWindow::onDrawerClose() {
  showDrawer(false);
}
