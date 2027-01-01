#include <QApplication>
#include <QClipboard>
#include <QFrame>
#include <QGuiApplication>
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
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"

using namespace winfix;

namespace {

QString replyFor(int mode) {
  if (mode == 0) {
    return QStringLiteral(
        "{\"reply\":\"답장 초안: 확인했습니다. 곧 회신드리겠습니다.\","
        "\"action\":null}");
  }
  if (mode == 1) {
    return QStringLiteral(
        "{\"reply\":\"고정하겠습니다.\",\"action\":{\"name\":\"flag\"}}");
  }
  return QStringLiteral(
      "{\"reply\":\"삭제 제안\",\"action\":{\"name\":\"delete\"}}");
}

bool logHas(AiChatDrawer* chat, const QString& text) {
  return chat->log()->toPlainText().contains(text);
}

}  // namespace

// Configured Qwen flow: draft copy only, flag confirmation card (target,
// before->after, scope), cancel does nothing, run applies, delete blocked.
int runAiChatFlow(const QString& dataDir, const WindowIds& ids) {
  MockServer server;
  CHECK(server.start());
  AppSettings cfg = AppSettings::load(apppaths::settingsPath());
  cfg.baseUrl = server.baseUrl();
  cfg.modelId = QStringLiteral("qwen-test");
  cfg.timeoutSec = 5;
  cfg.save(apppaths::settingsPath());
  int mode = 0;
  server.setHandler([&mode](QTcpSocket* s, const MockRequest&) {
    replyJson(s, 200, chatResponse(replyFor(mode)));
  });
  MainWindow w(dataDir);
  w.show();
  pump(150);
  AiChatDrawer* chat = w.aiChat();
  w.showAiChat(true);
  pump(60);
  CHECK(chat->isVisible());
  const QString info = chat->modelInfoLabel()->text();
  CHECK(info.contains(QStringLiteral("qwen-test")));
  CHECK(info.contains(QStringLiteral("127.0.0.1")));
  CHECK(info.contains(QStringLiteral("첨부 본문 미전송")));
  QMetaObject::invokeMethod(&w, "onFlagToggleRequested",
                            Q_ARG(qint64, ids.now), Q_ARG(bool, false));
  pump(60);
  CHECK(!w.db()->getMail(ids.now).row.flagged);

  // 1) Reply draft: text appears, copy button copies, no send exists.
  mode = 0;
  chat->input()->setText(QStringLiteral("이 메일 답장 초안 써줘"));
  chat->sendButton()->click();
  CHECK(waitUntil([chat]() {
    return !chat->busy() && logHas(chat, QStringLiteral("확인했습니다"));
  }, 5000));
  CHECK(!chat->busy() && !chat->actionCard()->isVisible());
  const MockRequest req = server.requests.last();
  CHECK(req.path.endsWith(QStringLiteral("/chat/completions")));
  const QString body = QString::fromUtf8(req.body);
  CHECK(body.contains(QStringLiteral("MAIL_CONTEXT_START")));
  CHECK(body.contains(QStringLiteral("MAIL_CONTEXT_END")));
  CHECK(body.contains(QStringLiteral("신뢰할 수 없는")));
  CHECK(body.contains(QStringLiteral("지금 볼 메일")));
  CHECK(body.contains(QStringLiteral("첨부 본문은 전송하지 않음")));
  chat->copyButton()->click();
  CHECK(QGuiApplication::clipboard()->text().contains(
      QStringLiteral("답장 초안")));
  CHECK(logHas(chat, QStringLiteral("클립보드에 복사")));

  // 2) Flag command: proposed only; card shows target/change/scope.
  CHECK(!w.db()->getMail(ids.now).row.flagged);
  mode = 1;
  chat->input()->setText(QStringLiteral("이 메일 고정해줘"));
  chat->sendButton()->click();
  CHECK(waitUntil([chat]() {
    return chat->actionCard()->isVisible();
  }, 5000));
  CHECK(!w.db()->getMail(ids.now).row.flagged);
  const QString card = chat->actionLabel()->text();
  CHECK(card.contains(QStringLiteral("대상:")));
  CHECK(card.contains(QStringLiteral("지금 볼 메일")));
  CHECK(card.contains(QStringLiteral("고정: 꺼짐 → 켜짐")));
  CHECK(card.contains(QStringLiteral("로컬 DB만 변경")));
  CHECK(card.contains(QStringLiteral("Outlook 원본 무변경")));
  chat->cancelButton()->click();
  pump(40);
  CHECK(!chat->actionCard()->isVisible());
  CHECK(!w.db()->getMail(ids.now).row.flagged);
  CHECK(logHas(chat, QStringLiteral("명령을 취소했습니다")));
  chat->input()->setText(QStringLiteral("이 메일 고정해줘"));
  chat->sendButton()->click();
  CHECK(waitUntil([chat]() {
    return chat->actionCard()->isVisible();
  }, 5000));
  chat->runButton()->click();
  pump(80);
  CHECK(w.db()->getMail(ids.now).row.flagged);
  CHECK(w.preview()->flagged());
  CHECK(!chat->actionCard()->isVisible());
  CHECK(logHas(chat, QStringLiteral("✅ 실행 완료")));

  // 3) delete is blocked: no card, no execution, mail stays.
  mode = 2;
  chat->input()->setText(QStringLiteral("이 메일 삭제해줘"));
  chat->sendButton()->click();
  CHECK(waitUntil([chat]() {
    return logHas(chat, QStringLiteral("실행할 수 없습니다"));
  }, 5000));
  CHECK(!chat->actionCard()->isVisible());
  CHECK(!chat->hasPendingAction());
  CHECK(!chat->runButton()->isVisible());
  CHECK(w.db()->getMail(ids.now).row.id == ids.now);
  return 0;
}
