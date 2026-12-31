#include "core/AppPaths.h"
#include "core/PstBackupService.h"
#include "ui/MainWindow.h"
#include "ui/PstBackupDialog.h"
#include "ui/PstImportDialog.h"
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

// PST 불러오기: reads an existing .pst into the local DB; the sidebar's
// PST 편지함 group fills in as soon as the worker commits.
void MainWindow::onPstImport() {
  if (!m_pstImportDialog) {
    m_pstImportDialog = new PstImportDialog(apppaths::dataDir(), {}, this);
    connect(m_pstImportDialog, &PstImportDialog::importFinished, this,
            [this](int imported) {
              refreshSidebar();
              reloadList();
              refreshBanner();
              enqueueUnclassified();
              setStatus(QStringLiteral("PST 불러오기 완료 — %1통 가져옴")
                            .arg(imported));
            });
  }
  m_pstImportDialog->show();
  m_pstImportDialog->raise();
  m_pstImportDialog->activateWindow();
}
