#include <QDateTime>

#include "core/AppPaths.h"
#include "core/EmlFolderSource.h"
#include "core/MailSource.h"
#include "core/MailSourceFactory.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

namespace {

QString accountOkMessage(IMailSource* src) {
  QString msg = QStringLiteral("연결 OK — ") + src->displayName();
  auto* eml = dynamic_cast<EmlFolderSource*>(src);
  if (eml) {
    msg += QStringLiteral(" · 메일 %1개").arg(eml->scanCount());
  }
  return msg;
}

}  // namespace

// "연결 OK" means the account works: save the settings right away so the
// chosen kind/folder survives a restart, then report it everywhere.
void MainWindow::onTestAccount() {
  if (!beginBusy()) {
    return;
  }
  const AppSettings s = mergedSettings(m_drawer->collect());
  std::unique_ptr<IMailSource> src = createMailSource(s);
  QString err;
  const bool ok = src->testConnection(&err);
  if (ok) {
    m_settings = s;
    m_settings.save(apppaths::settingsPath());
    const QString msg = accountOkMessage(src.get());
    m_drawer->setAccountStatus(true, msg);
    setStatus(msg);
  } else {
    m_drawer->setAccountStatus(false, err);
    setStatus(QStringLiteral("계정 연결 실패 — ") + err);
  }
  endBusy();
  if (ok && isOutlookComKind(s.sourceKind)) {
    syncFromOutlookAsync(m_settings);
    return;
  }
  if (ok && s.sourceKind == QStringLiteral("eml")) {
    initialImport();
    refreshSidebar();
    reloadList();
  }
}
