#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>

#include "AiChatUiUtil.h"
#include "Check.h"
#include "WindowFixture.h"
#include "ui/AiChatDrawer.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

using namespace winfix;

int runFlagUiChecks(MainWindow& w, const WindowIds& ids);
int runAiChatFlow(const QString& dataDir, const WindowIds& ids);
int runAiChatFlow2(const QString& dataDir, const WindowIds& ids);
int runAiChatPinChecks(const QString& dataDir, const WindowIds& ids);

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  app.setStyleSheet(theme::appStyle());
  QTemporaryDir tmp;
  const WindowIds ids = prepareData(tmp.path());
  {
    MainWindow w(tmp.path());
    w.show();
    pump(150);
    AiChatDrawer* chat = w.aiChat();
    CHECK(chat != nullptr);
    CHECK(!chat->isVisible());
    QToolButton* aiBtn = aichatui::aiButton(w);
    CHECK(aiBtn != nullptr);
    aiBtn->click();
    pump(80);
    CHECK(chat->isVisible() && aiBtn->isChecked());
    const QString info = chat->modelInfoLabel()->text();
    CHECK(info.contains(QStringLiteral("미설정")));
    CHECK(info.contains(QStringLiteral("전송")));
    CHECK(chat->log()->toPlainText().contains(
        QStringLiteral("AI가 아직 설정되지 않았습니다")));

    // Unconfigured local fallback: "검색 지금" proposes an FTS5 search and
    // nothing runs until [실행] is pressed.
    chat->input()->setText(QStringLiteral("검색 지금"));
    chat->sendButton()->click();
    pump(60);
    CHECK(chat->actionCard()->isVisible());
    CHECK(chat->hasPendingAction());
    CHECK(chat->pendingAction().name == QStringLiteral("search"));
    const QString card = chat->actionLabel()->text();
    CHECK(card.contains(QStringLiteral("대상:")));
    CHECK(card.contains(QStringLiteral("변경:")));
    CHECK(card.contains(QStringLiteral("적용 범위:")));
    CHECK(card.contains(QStringLiteral("메인 목록")));
    QLineEdit* box = w.findChild<QLineEdit*>(QStringLiteral("searchBox"));
    CHECK(box != nullptr && box->text().isEmpty());
    CHECK(w.listView()->selectableCount() == 5);
    chat->cancelButton()->click();
    pump(40);
    CHECK(!chat->actionCard()->isVisible());
    CHECK(w.listView()->selectableCount() == 5);

    // Confirm -> the main list jumps to the search result at once.
    chat->input()->setText(QStringLiteral("검색 지금"));
    chat->sendButton()->click();
    pump(60);
    chat->runButton()->click();
    pump(80);
    CHECK(box->text() == QStringLiteral("지금"));
    CHECK(w.listView()->selectableCount() == 1);
    CHECK(w.listView()->currentMailId() == ids.now);
    CHECK(chat->log()->toPlainText().contains(QStringLiteral("✅ 실행 완료")));
    box->setText(QString());
    pump(60);
    CHECK(w.listView()->selectableCount() == 5);
    chat->input()->setText(QStringLiteral("안녕"));
    chat->sendButton()->click();
    pump(40);
    CHECK(!chat->actionCard()->isVisible());
    CHECK(chat->log()->toPlainText().contains(QStringLiteral("로컬 검색은")));

    runFlagUiChecks(w, ids);
    aiBtn->click();
    pump(40);
    CHECK(!chat->isVisible());
    CHECK(!aiBtn->isChecked());
    // Opening the settings drawer also closes the AI chat panel.
    aiBtn->click();
    pump(40);
    CHECK(chat->isVisible());
    w.showDrawer(true);
    pump(40);
    CHECK(!chat->isVisible() && !aiBtn->isChecked());
    w.showDrawer(false);
  }
  runAiChatFlow(tmp.path(), ids);
  runAiChatFlow2(tmp.path(), ids);
  runAiChatPinChecks(tmp.path(), ids);
  return finishTest("sol_aichat_ui_tests");
}
