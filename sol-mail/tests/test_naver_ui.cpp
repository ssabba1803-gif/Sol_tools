#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>

#include "Check.h"
#include "ui/NaverImapPanel.h"
#include "ui/SettingsDrawer.h"

int runNaverUiChecks() {
  SettingsDrawer d;
  NaverImapPanel* panel = d.naverPanel();
  CHECK(panel != nullptr);
  if (!panel) {
    return g_failures;
  }
  AppSettings def;
  d.load(def);
  CHECK(panel->isHidden());
  AppSettings nv;
  nv.sourceKind = QStringLiteral("naver_imap");
  nv.naverImapAccount = QStringLiteral("id@naver.com");
  nv.naverImapPassword = QStringLiteral("app-secret");
  nv.naverImapRecent = 50;
  d.load(nv);
  CHECK(!panel->isHidden());
  const AppSettings got = d.collect();
  CHECK(got.sourceKind == QStringLiteral("naver_imap"));
  CHECK(got.naverImapAccount == QStringLiteral("id@naver.com"));
  CHECK(got.naverImapPassword == QStringLiteral("app-secret"));
  CHECK(got.naverImapRecent == 50);
  CHECK(got.naverImapHost == QStringLiteral("imap.naver.com"));
  CHECK(got.naverImapPort == 993);
  CHECK(panel->passwordEdit()->echoMode() == QLineEdit::Password);
  CHECK(panel->recentSpin()->value() == 50);
  CHECK(panel->serverLabel()->text().contains(
      QStringLiteral("imap.naver.com")));
  CHECK(panel->serverLabel()->text().contains(QStringLiteral("993")));
  CHECK(panel->hintLabel()->text().contains(QStringLiteral("POP3/IMAP")));
  CHECK(panel->hintLabel()->text().contains(QStringLiteral("앱 비밀번호")));
  CHECK(panel->testButton()->text() == QStringLiteral("연결 테스트"));
  CHECK(panel->syncButton()->text() == QStringLiteral("동기화"));
  CHECK(panel->disconnectButton()->text() == QStringLiteral("연결 해제"));
  CHECK(panel->backupButton()->text() ==
        QStringLiteral("백업(EML 내보내기)"));
  CHECK(panel->restoreButton()->text() ==
        QStringLiteral("백업을 받은메일함으로 복원"));
  // Every Naver action button forwards to the drawer's signal.
  QSignalSpy testSpy(&d, &SettingsDrawer::testAccountRequested);
  QSignalSpy syncSpy(&d, &SettingsDrawer::naverSyncRequested);
  QSignalSpy offSpy(&d, &SettingsDrawer::naverDisconnectRequested);
  QSignalSpy backupSpy(&d, &SettingsDrawer::backupNowRequested);
  QSignalSpy restoreSpy(&d, &SettingsDrawer::naverRestoreRequested);
  panel->testButton()->click();
  panel->syncButton()->click();
  panel->disconnectButton()->click();
  panel->backupButton()->click();
  panel->restoreButton()->click();
  CHECK(testSpy.count() == 1);
  CHECK(syncSpy.count() == 1);
  CHECK(offSpy.count() == 1);
  CHECK(backupSpy.count() == 1);
  CHECK(restoreSpy.count() == 1);
  // Disconnect clears the visible app password.
  panel->clearPassword();
  CHECK(panel->passwordEdit()->text().isEmpty());
  // Switching the combo back hides the Naver panel.
  d.load(def);
  CHECK(panel->isHidden());
  return g_failures;
}
