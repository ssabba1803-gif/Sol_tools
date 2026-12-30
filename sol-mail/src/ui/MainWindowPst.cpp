#include "core/PstBackupService.h"
#include "ui/MainWindow.h"
#include "ui/PstBackupDialog.h"
#include "ui/SettingsDrawer.h"

void MainWindow::onPstBackup() {
  if (m_pstDialog) {
    m_pstDialog->show();
    m_pstDialog->raise();
    m_pstDialog->activateWindow();
    return;
  }
  m_pstDialog = new PstBackupDialog(pstbackup::defaultPstPath(), {}, this);
  m_pstDialog->show();
  m_pstDialog->raise();
  m_pstDialog->activateWindow();
}
