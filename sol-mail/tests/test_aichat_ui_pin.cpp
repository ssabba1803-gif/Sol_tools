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

QString replyFlag() {
  return QStringLiteral(
      "{\"reply\":\"고정하겠습니다.\",\"action\":{\"name\":\"flag\"}}");
}

bool logHas(AiChatDrawer* chat, const QString& text) {
  return chat->log()->toPlainText().contains(text);
}

}  // namespace

// Min MEDIUM: after the confirmation card is shown for mail A, selecting B
// and pressing [실행] must still change A (the mail the card described), never
// the newly selected B.
int runAiChatPinChecks(const QString& dataDir, const WindowIds& ids) {
  MockServer server;
  CHECK(server.start());
  AppSettings cfg = AppSettings::load(apppaths::settingsPath());
  cfg.baseUrl = server.baseUrl();
  cfg.modelId = QStringLiteral("qwen-test");
  cfg.timeoutSec = 5;
  cfg.save(apppaths::settingsPath());
  bool hold = false;
  QTcpSocket* held = nullptr;
  server.setHandler([&hold, &held](QTcpSocket* s, const MockRequest&) {
    if (hold) {
      held = s;
      return;
    }
    replyJson(s, 200, chatResponse(replyFlag()));
  });
  MainWindow w(dataDir);
  w.show();
  pump(150);
  AiChatDrawer* chat = w.aiChat();
  w.showAiChat(true);
  pump(60);
  QMetaObject::invokeMethod(&w, "onFlagToggleRequested",
                            Q_ARG(qint64, ids.now), Q_ARG(bool, false));
  QMetaObject::invokeMethod(&w, "onFlagToggleRequested",
                            Q_ARG(qint64, ids.info), Q_ARG(bool, false));
  pump(40);
  w.listView()->selectMail(ids.now);
  pump(80);
  CHECK(!w.db()->getMail(ids.now).row.flagged);
  CHECK(!w.db()->getMail(ids.info).row.flagged);
  chat->input()->setText(QStringLiteral("이 메일 고정해줘"));
  chat->sendButton()->click();
  CHECK(waitUntil([chat]() {
    return chat->actionCard()->isVisible();
  }, 5000));
  const QString card = chat->actionLabel()->text();
  CHECK(card.contains(QStringLiteral("지금 볼 메일")));
  CHECK(card.contains(QStringLiteral("고정: 꺼짐 → 켜짐")));

  // The list selection moves to another mail while the card is pending.
  w.listView()->selectMail(ids.info);
  pump(80);
  CHECK(w.listView()->currentMailId() == ids.info);
  chat->runButton()->click();
  pump(80);
  CHECK(w.db()->getMail(ids.now).row.flagged);
  CHECK(!w.db()->getMail(ids.info).row.flagged);
  CHECK(logHas(chat, QStringLiteral("✅ 실행 완료 — 1통 고정")));

  // Min MEDIUM: the list selection moves while the AI reply is still pending.
  // The card and [실행] must stay on the mail selected when the question was
  // sent (참고 공지), not on the newly selected one (새 안내).
  CHECK(!w.db()->getMail(ids.info).row.flagged);
  w.listView()->selectMail(ids.info);
  pump(80);
  CHECK(w.listView()->currentMailId() == ids.info);
  hold = true;
  chat->input()->setText(QStringLiteral("이 메일 고정해줘"));
  chat->sendButton()->click();
  CHECK(waitUntil([&held]() { return held != nullptr; }, 3000));
  CHECK(chat->busy());
  w.listView()->selectMail(ids.fresh);
  pump(80);
  CHECK(w.listView()->currentMailId() == ids.fresh);
  replyJson(held, 200, chatResponse(replyFlag()));
  CHECK(waitUntil([chat]() {
    return chat->actionCard()->isVisible();
  }, 5000));
  const QString late = chat->actionLabel()->text();
  CHECK(late.contains(QStringLiteral("참고 공지")));
  CHECK(!late.contains(QStringLiteral("새 안내")));
  CHECK(late.contains(QStringLiteral("고정: 꺼짐 → 켜짐")));
  chat->runButton()->click();
  pump(80);
  CHECK(w.db()->getMail(ids.info).row.flagged);
  CHECK(!w.db()->getMail(ids.fresh).row.flagged);
  return 0;
}
