#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <iostream>

#include "Check.h"
#include "SmokeShots.h"
#include "ui/AiChatDrawer.h"
#include "ui/MailListView.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"

namespace smokeutil {
namespace {

int failures = 0;

void expect(bool cond, const char* what) {
  if (cond) {
    return;
  }
  ++failures;
  std::cerr << "SMOKE FAIL: " << what << "\n";
}

}  // namespace

// v1.5 captures: charcoal main screen with flag + 안 읽음/고정 chips, and the
// right-side AI chat drawer with a command confirmation card.
int v15Shots(MainWindow& w, qint64 importantId, const QString& outDir) {
  failures = 0;
  MailListView* lv = w.listView();
  lv->selectMail(importantId);
  pump(160);
  if (!w.db()->getMail(importantId).row.flagged) {
    w.preview()->flagButton()->click();
    pump(90);
  }
  expect(w.db()->getMail(importantId).row.flagged, "important flagged");
  expect(w.preview()->flagButton()->isChecked(), "preview flag checked");
  expect(w.preview()->flagButton()->text().contains(QStringLiteral("고정됨")),
         "preview flag label");
  expect(w.grab().save(outDir +
                       QStringLiteral("/solmail_v15_charcoal_main.png")),
         "main shot save");
  // Unflag so the confirmation card shows a real before->after change.
  w.preview()->flagButton()->click();
  pump(80);
  AiChatDrawer* chat = w.aiChat();
  chat->setAiAvailable(true);
  chat->setModelInfo(QStringLiteral("qwen3-coder-30b-instruct"),
                     QStringLiteral("http://127.0.0.1:8000/v1"));
  w.showAiChat(true);
  pump(110);
  expect(chat->isVisible(), "ai chat visible");
  chat->appendUser(QStringLiteral("이 메일 고정하고 답장 초안도 써줘"));
  chat->presentReply(
      QStringLiteral(
          "{\"reply\":\"답장 초안: 타이밍 위반 파형 확인했습니다. 금요일까지 "
          "회신드리겠습니다.\\n이 메일을 고정(★)해 두겠습니다.\","
          "\"action\":{\"name\":\"flag\"}}"),
      412);
  pump(150);
  expect(chat->actionCard()->isVisible(), "action card visible");
  expect(chat->actionLabel()->text().contains(QStringLiteral("대상:")),
         "card target");
  expect(chat->actionLabel()->text().contains(QStringLiteral("로컬 DB만 변경")),
         "card scope");
  expect(chat->modelInfoLabel()->text().contains(
             QStringLiteral("첨부 본문 미전송")),
         "model transparency line");
  expect(w.grab().save(outDir +
                       QStringLiteral("/solmail_v15_charcoal_aichat.png")),
         "ai shot save");
  chat->cancelButton()->click();
  pump(60);
  w.showAiChat(false);
  pump(60);
  return failures;
}

}  // namespace smokeutil
