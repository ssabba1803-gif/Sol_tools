#include <QCloseEvent>
#include <QLayout>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>

#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

void MainWindow::showDrawer(bool on) {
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
  QMainWindow::closeEvent(e);
}

void MainWindow::onDrawerClose() {
  showDrawer(false);
}

