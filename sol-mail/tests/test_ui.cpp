#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalSpy>

#include "Check.h"
#include "ui/NaverImapPanel.h"
#include "ui/SettingsDrawer.h"
#include "ui/MailListColors.h"
#include "ui/Theme.h"

int runRenderChecks();
int runNaverUiChecks();

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  runRenderChecks();
  runNaverUiChecks();

  SettingsDrawer d;
  CHECK(d.tabCount() == 3);
  CHECK(d.tabButton(0)->text() == QStringLiteral("메일 계정"));
  CHECK(d.tabButton(1)->text() == QStringLiteral("AI (LLM)"));
  CHECK(d.tabButton(2)->text() == QStringLiteral("백업 · 정리"));
  d.setTab(2);
  CHECK(d.tab() == 2);
  d.setTab(0);
  CHECK(d.tab() == 0);
  // Three kinds: Classic Outlook COM, .eml folder, Naver IMAP (read-only).
  CHECK(d.kindCombo()->count() == 3);
  CHECK(d.kindCombo()->itemData(0).toString() == QStringLiteral("com"));
  CHECK(d.kindCombo()->itemData(1).toString() == QStringLiteral("eml"));
  CHECK(d.kindCombo()->itemData(2).toString() ==
        QStringLiteral("naver_imap"));
  CHECK(d.kindCombo()->itemText(2).contains(QStringLiteral("IMAP")));
  // 7 drawer fields + Naver account/password + spin/time editor internals.
  CHECK(d.findChildren<QLineEdit*>().size() < 14);
  // The Naver app-password field is a masked QLineEdit::Password one.
  bool pwField = false;
  for (QLineEdit* e : d.findChildren<QLineEdit*>()) {
    if (e->echoMode() == QLineEdit::Password &&
        e->placeholderText().contains(QStringLiteral("비밀번호"))) {
      pwField = true;
    }
  }
  CHECK(pwField);
  AppSettings def;
  d.load(def);
  AppSettings got = d.collect();
  CHECK(got.sourceKind == QStringLiteral("eml"));
  CHECK(got.syncInbox && got.syncSent && got.syncDeleted);
  CHECK(!got.importantToast);
  CHECK(!got.thinking);
  CHECK(got.timeoutSec == 30);
  CHECK(got.backupPeriod == QStringLiteral("daily"));
  CHECK(got.backupTime == QStringLiteral("00:00"));
  CHECK(got.weeklyScanTime == QStringLiteral("06:00"));
  bool foundInbox = false;
  bool foundSent = false;
  for (QCheckBox* c : d.findChildren<QCheckBox*>()) {
    if (c->text() == QStringLiteral("받은편지함")) {
      foundInbox = c->isChecked();
    }
    if (c->text() == QStringLiteral("보낸편지함")) {
      foundSent = c->isChecked();
    }
  }
  CHECK(foundInbox && foundSent);
  AppSettings custom;
  custom.sourceKind = QStringLiteral("com");
  custom.emlFolder = QStringLiteral("C:/Mail/eml");
  custom.baseUrl = QStringLiteral("http://127.0.0.1:8000/v1");
  custom.modelId = QStringLiteral("qwen3");
  custom.timeoutSec = 99999;  // clamped to 3600
  custom.backupPeriod = QStringLiteral("weekly");
  custom.backupTime = QStringLiteral("02:30");
  custom.weeklyScanTime = QStringLiteral("07:15");
  custom.importantToast = true;
  custom.syncInbox = false;
  custom.syncFolders = QStringLiteral("Projects, Archive");
  d.load(custom);
  got = d.collect();
  CHECK(got.sourceKind == QStringLiteral("com"));
  CHECK(got.emlFolder == QStringLiteral("C:/Mail/eml"));
  CHECK(got.baseUrl == QStringLiteral("http://127.0.0.1:8000/v1"));
  CHECK(got.timeoutSec == 3600);
  CHECK(got.backupPeriod == QStringLiteral("weekly"));
  CHECK(got.backupTime == QStringLiteral("02:30"));
  CHECK(got.weeklyScanTime == QStringLiteral("07:15"));
  CHECK(got.importantToast && !got.syncInbox && got.syncSent);
  CHECK(got.syncFolders == QStringLiteral("Projects, Archive"));
  // A legacy "imap" setting falls back to Classic Outlook COM.
  custom.sourceKind = QStringLiteral("imap");
  d.load(custom);
  CHECK(d.collect().sourceKind == QStringLiteral("com"));
  // AI tab: mini test chat sends the typed question on 보내기 / Enter.
  d.setTab(1);
  QSignalSpy chatSpy(&d, &SettingsDrawer::chatTestRequested);
  d.chatInput()->setText(QStringLiteral("연결됐어?"));
  d.chatSendButton()->click();
  CHECK(chatSpy.count() == 1);
  CHECK(chatSpy.at(0).at(0).toString() == QStringLiteral("연결됐어?"));
  d.chatInput()->setText(QStringLiteral("두 번째"));
  d.chatInput()->returnPressed();
  CHECK(chatSpy.count() == 2);
  d.appendChatLine(QStringLiteral("나"), QStringLiteral("안녕"));
  CHECK(d.chatLog()->toPlainText().contains(QStringLiteral("안녕")));
  d.setChatBusy(true);
  CHECK(!d.chatSendButton()->isEnabled());
  d.setChatBusy(false);
  CHECK(d.chatSendButton()->isEnabled());
  d.setBusy(true);
  for (QPushButton* b : d.findChildren<QPushButton*>()) {
    if (b->text() == QStringLiteral("지금 백업") ||
        b->text() == QStringLiteral("계정 연결 테스트")) {
      CHECK(!b->isEnabled());
    }
  }
  d.setBusy(false);
  CHECK(d.pstImportButton() != nullptr);
  CHECK(d.pstImportButton()->text() == QStringLiteral("PST 불러오기…"));
  // Read rows are dimmer than unread ones (읽은 메일 어둡게).
  const MailRowColors unread = mailRowColors(false, false);
  const MailRowColors read = mailRowColors(true, false);
  CHECK(read.sender != unread.sender);
  CHECK(read.sender.lightness() < unread.sender.lightness());
  CHECK(read.subject.lightness() < unread.subject.lightness());
  CHECK(read.time.lightness() < unread.time.lightness());
  CHECK(unread.boldSender && !read.boldSender);
  CHECK(mailRowColors(true, true).sender == QColor(QStringLiteral("#FFFFFF")));
  CHECK(theme::appStyle().contains(QStringLiteral("#8B5CF6")));
  // v1.5 charcoal palette (no near-black #141418 left in the app style).
  CHECK(theme::appStyle().contains(QStringLiteral("#26262B")));
  CHECK(theme::appStyle().contains(QStringLiteral("#2B2B30")));
  CHECK(theme::appStyle().contains(QStringLiteral("#3A3A44")));
  CHECK(theme::appStyle().contains(QStringLiteral("#3C3C46")));
  CHECK(!theme::appStyle().contains(QStringLiteral("#141418")));
  return finishTest("sol_ui_tests");
}
