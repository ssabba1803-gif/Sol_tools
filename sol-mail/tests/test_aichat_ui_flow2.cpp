#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTcpSocket>

#include "Check.h"
#include "MockReplies.h"
#include "MockServer.h"
#include "WindowFixture.h"
#include "core/AppPaths.h"
#include "core/AppSettings.h"
#include "core/MailDatabase.h"
#include "ui/AiChatDrawer.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"

using namespace winfix;

namespace {

QString replyFor(int mode) {
  if (mode == 3) {
    return QStringLiteral(
        "{\"reply\":\"안 읽음으로 바꿉니다.\",\"action\":"
        "{\"name\":\"mark_unread\"}}");
  }
  return QStringLiteral(
      "{\"reply\":\"백업 시각을 바꿉니다.\",\"action\":"
      "{\"name\":\"reschedule_backup\",\"arg\":\"백업 새벽 2시로 바꿔 줘\"}}");
}

bool logHas(AiChatDrawer* chat, const QString& text) {
  return chat->log()->toPlainText().contains(text);
}

}  // namespace

// Configured flow part 2: mark_unread (read->unread card) and
// reschedule_backup (SchedulePhrase applies to settings after [실행]).
int runAiChatFlow2(const QString& dataDir, const WindowIds& ids) {
  MockServer server;
  CHECK(server.start());
  AppSettings cfg = AppSettings::load(apppaths::settingsPath());
  cfg.baseUrl = server.baseUrl();
  cfg.modelId = QStringLiteral("qwen-test");
  cfg.timeoutSec = 5;
  cfg.save(apppaths::settingsPath());
  int mode = 3;
  server.setHandler([&mode](QTcpSocket* s, const MockRequest&) {
    replyJson(s, 200, chatResponse(replyFor(mode)));
  });
  MainWindow w(dataDir);
  w.show();
  pump(150);
  AiChatDrawer* chat = w.aiChat();
  w.showAiChat(true);
  pump(60);
  w.listView()->selectMail(ids.now);
  pump(60);

  // mark_unread: card shows current state -> next state; nothing before run.
  CHECK(w.db()->getMail(ids.now).row.isRead);
  mode = 3;
  chat->input()->setText(QStringLiteral("안 읽음으로 해줘"));
  chat->sendButton()->click();
  CHECK(waitUntil([chat]() {
    return chat->actionCard()->isVisible();
  }, 5000));
  const QString card = chat->actionLabel()->text();
  CHECK(card.contains(QStringLiteral("읽음 → 안 읽음")));
  CHECK(card.contains(QStringLiteral("로컬 DB만 변경")));
  CHECK(w.db()->getMail(ids.now).row.isRead);
  chat->runButton()->click();
  pump(60);
  CHECK(!w.db()->getMail(ids.now).row.isRead);
  CHECK(logHas(chat, QStringLiteral("✅ 실행 완료")));
  CHECK(logHas(chat, QStringLiteral("안 읽음으로 표시")));

  // reschedule_backup: existing SchedulePhrase applies after [실행] only.
  mode = 4;
  chat->input()->setText(QStringLiteral("백업 새벽 2시로 바꿔 줘"));
  chat->sendButton()->click();
  CHECK(waitUntil([chat]() {
    return chat->actionCard()->isVisible();
  }, 5000));
  const QString card2 = chat->actionLabel()->text();
  CHECK(card2.contains(QStringLiteral("자동 백업 스케줄")));
  CHECK(card2.contains(QStringLiteral("Sol Mail 백업 일정만 변경")));
  CHECK(card2.contains(QStringLiteral("Outlook 원본 무변경")));
  CHECK(w.settings().backupTime != QStringLiteral("02:00"));
#ifndef Q_OS_WIN
  // On Windows the action also re-registers schtasks; CI only checks up to
  // the confirmation card and cancels to avoid touching the runner.
  chat->runButton()->click();
  pump(60);
  CHECK(w.settings().backupTime == QStringLiteral("02:00"));
  CHECK(logHas(chat, QStringLiteral("자동 백업 일정을 02:00")));
  CHECK(logHas(chat, QStringLiteral("✅ 실행 완료")));
#else
  chat->cancelButton()->click();
  pump(40);
  CHECK(w.settings().backupTime != QStringLiteral("02:00"));
#endif
  return 0;
}
