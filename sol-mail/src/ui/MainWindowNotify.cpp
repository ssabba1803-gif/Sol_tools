#include <QApplication>
#include <QSystemTrayIcon>

#include "core/NotifyPolicy.h"
#include "ui/IconLoader.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

void MainWindow::notifyImportantMail(qint64 mailId, const QString& subject) {
  const notify::Action a = notify::decide(Priority::Now, isActiveWindow(),
                                          m_settings.importantToast);
  if (!a.badge) {
    return;
  }
  m_badgeIds.insert(mailId);
  setBadge(true);
  if (a.alert) {
    QApplication::alert(this, 0);
  }
  if (a.toast) {
    showTrayToast(subject);
  }
}

void MainWindow::setBadge(bool on) {
  if (m_badgeOn == on) {
    return;
  }
  m_badgeOn = on;
  setWindowIcon(on ? iconloader::badgeIcon(64) : iconloader::appIcon());
  setWindowTitle(on ? QStringLiteral("● 새 중요 메일 — Sol Mail")
                    : QStringLiteral("Sol Mail"));
  emit badgeChanged(on);
}

void MainWindow::clearBadge() {
  m_badgeIds.clear();
  setBadge(false);
}

void MainWindow::showTrayToast(const QString& subject) {
  if (!QSystemTrayIcon::isSystemTrayAvailable()) {
    return;
  }
  if (!m_tray) {
    m_tray = new QSystemTrayIcon(iconloader::appIcon(), this);
    m_tray->show();
  }
  m_tray->showMessage(QStringLiteral("🔴 지금 볼 것"), subject,
                      QSystemTrayIcon::Information, 5000);
}

void MainWindow::onMailClassified(qint64 id, const Classification& c,
                                  bool ok) {
  if (!ok) {
    return;
  }
  refreshSidebar();
  reloadList();
  if (c.priority == Priority::Now) {
    const MailDetail d = m_db.getMail(id);
    notifyImportantMail(id, d.row.subject);
  }
}

void MainWindow::onAiDrained() {}
