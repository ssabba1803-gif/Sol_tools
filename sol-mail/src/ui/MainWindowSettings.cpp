#include "core/AppPaths.h"
#include "core/AiQueue.h"
#include "core/MailSourceFactory.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

AppSettings MainWindow::mergedSettings(const AppSettings& s) const {
  AppSettings m = s;
  m.listMode = m_settings.listMode;
  m.sidebarOpen = m_settings.sidebarOpen;
  return m;
}

void MainWindow::loadSettingsIntoDrawer() {
  m_drawer->load(m_settings);
  updatePwBanner();
}

void MainWindow::onDrawerSave(const AppSettings& s) {
  m_settings = mergedSettings(s);
  m_settings.save(apppaths::settingsPath());
  m_ai.setConfig(m_settings);
  m_drawer->load(m_settings);
  updatePwBanner();
  refreshSidebar();
  reloadList();
  refreshBanner();
  if (m_settings.baseUrl.trimmed().isEmpty()) {
    m_aiQueue->stop();
  } else {
    m_aiQueue->resume();
    enqueueUnclassified();
  }
  m_drawer->setBackupStatus(true, QStringLiteral("저장했습니다."));
  if (isOutlookComKind(m_settings.sourceKind)) {
    syncFromOutlookAsync(m_settings);
  }
}
