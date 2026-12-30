#include "ui/MainWindow.h"

#include <QApplication>
#include <QSystemTrayIcon>

#include "core/NotifyPolicy.h"
#include "net/ChatClient.h"
#include "ui/AppIcon.h"
#include "ui/ChatView.h"
#include "ui/SettingsDrawer.h"
#include "ui/TitleBar.h"

void MainWindow::onSettingsToggled(bool on) { showDrawer(on); }

void MainWindow::onSaveSettings(const AppSettings& s) {
  m_settings = s;
  m_settings.fontPx = m_chat->fontPx();
  m_settings.save(m_settingsFile);
  applySettings(m_settings);
  m_drawer->setTestStatus(!s.baseUrl.isEmpty() && !m_connFailed,
                          m_connFailed ? QStringLiteral("연결 실패")
                                       : QStringLiteral("설정 저장됨"));
  refreshConversations();
}

void MainWindow::onTestRequested(const QString& baseUrl,
                                 const QString& key,
                                 const QString& modelId) {
  m_drawer->setTestStatus(true, QStringLiteral("테스트 중…"));
  m_client->setNetworkOptions(m_settings.bypassProxy,
                              m_settings.allowSelfSigned);
  m_client->testConnection(baseUrl, key, modelId);
}

void MainWindow::onTestFinished(bool ok, int, const QString& msg) {
  m_drawer->setTestStatus(ok, msg);
  if (!m_settings.baseUrl.trimmed().isEmpty()) {
    m_connFailed = !ok;
    updateConnState();
  }
}

void MainWindow::onFetchModelsRequested(const QString& baseUrl,
                                        const QString& key) {
  m_drawer->setModelsStatus(
      QStringLiteral("모델 목록 불러오는 중…"), true);
  m_client->fetchModels(baseUrl, key);
}

void MainWindow::onModelsFetched(const QStringList& ids) {
  m_drawer->setModels(ids);
}

void MainWindow::onModelsError(const QString& msg) {
  m_drawer->setModelsStatus(QStringLiteral("모델 목록 실패: ") + msg,
                            false);
}

void MainWindow::notifyDone(bool ok) {
  const NotifyAction a =
      notify::decide(m_settings.quietNotify, m_settings.toastPopup,
                     isActiveWindow(), ok);
  if (!a.badge && !a.flash && !a.toast) {
    return;
  }
  if (a.badge) {
    setDoneBadge(true);
  }
  if (a.flash) {
    QApplication::alert(this, 0);
  }
  ensureTray();  // always create tray icon (even with default quiet mode)
  if (m_tray) {
    m_tray->setIcon(m_badgeOn ? appicon::badge() : appicon::base());
  }
  if (a.toast && m_tray) {
    m_tray->showMessage(QStringLiteral("Qwen Launcher"),
                        QStringLiteral("답변이 완료되었습니다"),
                        appicon::badge(), 4000);
  }
}

void MainWindow::ensureTray() {
  if (m_tray || !QSystemTrayIcon::isSystemTrayAvailable()) {
    return;
  }
  m_tray = new QSystemTrayIcon(this);
  m_tray->setIcon(m_badgeOn ? appicon::badge() : appicon::base());
  m_tray->setToolTip(QStringLiteral("Qwen Launcher"));
  connect(m_tray, &QSystemTrayIcon::activated, this, [this]() {
    showNormal();
    raise();
    activateWindow();
    setDoneBadge(false);
  });
  m_tray->show();
}
