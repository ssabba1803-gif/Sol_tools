#pragma once

#include <QApplication>
#include <QDateTime>
#include <QElapsedTimer>
#include <QScrollArea>
#include <QScrollBar>
#include <QThread>
#include <iostream>

#include "SmokeData.h"
#include "agent/AgentTypes.h"
#include "core/CommandPlanner.h"
#include "core/Settings.h"
#include "ui/AppIcon.h"
#include "ui/ChatView.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"
#include "ui/TitleBar.h"
inline void smokePump(int ms) {
  QElapsedTimer t;
  t.start();
  while (t.elapsed() < ms) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(5);
  }
}
inline void smokeCheck(int& failures, bool cond, const char* what) {
  if (!cond) {
    ++failures;
    std::cerr << "SMOKE FAIL: " << what << "\n";
  }
}
inline QWidget* smokeNamed(QWidget* root, const char* name) {
  return root->findChild<QWidget*>(QString::fromLatin1(name));
}
inline void smokeClearChat(ChatView* chat) {
  chat->clearAll();
  QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
  QCoreApplication::processEvents();
}
inline void smokeFirstRun(MainWindow& w, const QString& outDir, int& fail) {
  smokePump(120);
  smokeCheck(fail, w.windowTitle() == QStringLiteral("Qwen Launcher"),
             "title");
  smokeCheck(fail, appicon::usesResourceIcon(), "qwen icon resource");
  QWidget* hint = smokeNamed(w.titleBar(), "setupHint");
  QWidget* badge = smokeNamed(w.titleBar(), "statusBadge");
  smokeCheck(fail, hint && hint->isVisible(), "first-run hint visible");
  smokeCheck(fail, badge && !badge->isVisible(), "offline badge hidden");
  smokeCheck(fail, w.grab().save(outDir + "/00_first_run_hint.png"),
             "shot0 save");
}
inline void smokeBrandIcon(MainWindow& w, const QString& outDir, int& fail) {
  const qint64 baseKey = w.windowIcon().cacheKey();
  appicon::basePixmap(64).save(outDir + "/icon_base.png");
  appicon::badgePixmap(64).save(outDir + "/icon_badge.png");
  smokeCheck(fail,
             appicon::basePixmap(64).toImage() !=
                 appicon::badgePixmap(64).toImage(),
             "base/badge pixmaps differ");
  w.setDoneBadge(true);
  smokeCheck(fail, w.windowIcon().cacheKey() != baseKey, "badge icon changes");
  smokeCheck(fail, w.windowTitle().contains(QStringLiteral("답변 완료")),
             "badge title");
  smokePump(20);
  w.setDoneBadge(false);
  smokeCheck(fail, w.windowIcon().cacheKey() == baseKey,
             "badge icon restores");
  smokeCheck(fail, w.windowTitle() == QStringLiteral("Qwen Launcher"),
             "title restores");
}
inline void smokeChatAndDrawer(MainWindow& w, const AppSettings& s,
                               const QString& outDir, int& fail) {
  ChatView* chat = w.chatView();
  chat->addUserMessage(
      QStringLiteral("rstn1~4를 USE_FPGA일 때만 1FF 지연 복제해 줘"),
      {QStringLiteral("chip_top.v (1.8 KB)")}, false);
  const int a1 = chat->addAssistantMessage();
  chat->appendAssistant(a1, QString::fromUtf8(kAnswer));
  chat->addUserMessage(
      QStringLiteral("MS_ctrl, LE_ctrl ifndef도 같이 예시 줘"), {}, true);
  smokePump(260);
  smokeCheck(fail, w.grab().save(outDir + "/01_chat_code_queue.png"),
             "shot1 save");
  w.showDrawer(true);
  w.drawer()->load(s);
  w.drawer()->setModels({QStringLiteral("qwen3-coder-30b-instruct"),
                         QStringLiteral("qwen2.5-coder-32b-instruct")});
  w.drawer()->setModelsStatus(
      QStringLiteral("모델 2개 불러옴 — 선택하면 Model ID에 적용"), true);
  w.drawer()->setTestStatus(true, QStringLiteral("200 OK (응답 180ms)"));
  w.drawer()->setConversations(
      {{QStringLiteral("c1"), QStringLiteral("rstn 1FF 지연 복제"),
        QDateTime::currentDateTime()}},
      QStringLiteral("c1"));
  smokePump(180);
  smokeCheck(fail, w.grab().save(outDir + "/02_settings_drawer.png"),
             "shot2 save");
  if (QScrollArea* sa = w.drawer()->findChild<QScrollArea*>()) {
    sa->verticalScrollBar()->setValue(620);
  }
  smokePump(120);
  smokeCheck(fail, w.grab().save(outDir + "/03_settings_agent_mode.png"),
             "shot3 save");
  w.showDrawer(false);
}
inline void smokeCards(MainWindow& w, const AppSettings& s,
                       const QString& outDir, int& fail) {
  ChatView* chat = w.chatView();
  smokeClearChat(chat);
  chat->addUserMessage(
      QStringLiteral("Z:\\\\sim\\\\run1 로그 확인하고 make 다시 돌려줘"), {},
      false);
  chat->addLogCard(QStringLiteral("로그 자동 발췌 · run1 (2개 파일, 4건)"),
                   QString::fromUtf8(kExcerpt), true);
  const CommandPlan plan = cmd::planMake(
      QStringLiteral("Z:\\\\sim\\\\run1"), QStringLiteral("make 다시 돌려줘"),
      s.sshHost, s.pathMap);
  smokeCheck(fail, plan.valid, "ssh plan valid");
  chat->addConfirmCard(plan);
  smokePump(180);
  smokeCheck(fail, w.grab().save(outDir + "/04_log_make_confirm.png"),
             "shot4 save");
  smokeClearChat(chat);
  chat->addUserMessage(QStringLiteral("로그 정리 스크립트 고쳐줘"), {}, false);
  chat->addToolCard(
      11, QStringLiteral("파일 편집 · tools/merge.py"),
      QStringLiteral("tools/merge.py\n- open(p)\n+ open(p, encoding='utf-8')"),
      true);
  const int c2 = chat->addToolCard(
      12, QStringLiteral("실행 · python3 tools/merge.py"),
      QStringLiteral("실행 명령:\npython3 tools/merge.py"), false);
  ToolResult tr;
  tr.tool = QStringLiteral("run");
  tr.ok = true;
  tr.summary = QStringLiteral("실행 · python3 tools/merge.py");
  tr.output = QStringLiteral("merged 42 lines\nsaved out/merged.log");
  tr.changedFiles = {QStringLiteral("tools/merge.py")};
  tr.canUndo = true;
  chat->updateToolCard(c2, tr);
  smokePump(180);
  smokeCheck(fail, w.grab().save(outDir + "/05_tool_cards_auto.png"),
             "shot5 save");
}