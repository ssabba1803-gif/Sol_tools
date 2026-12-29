#include <QDir>
#include <QFile>

#include "Check.h"
#include "LoopCases.h"
#include "core/ChatStore.h"
#include "net/ChatClient.h"
#include "session/ChatSession.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  LoopEnv env;
  CHECK(env.start());
  const QString root = env.tmp.path();
  ChatStore store(root + "/chats");
  ChatClient client;

  // A) Auto mode: tool block -> write_file executes -> second step answers.
  AppSettings s = env.settings(true, 4);
  ChatSession autoSess(&client, &store);
  autoSess.setSettings(&s);
  int toolsAdded = 0;
  int toolsUpdated = 0;
  bool lastToolOk = false;
  bool finished = false;
  bool lastAborted = true;
  QObject::connect(&autoSess, &ChatSession::toolAdded,
                   [&](int, const QString&, const QString&, bool confirm) {
                     ++toolsAdded;
                     CHECK(!confirm);
                   });
  QObject::connect(&autoSess, &ChatSession::toolUpdated,
                   [&](int, const ToolResult& r) {
                     ++toolsUpdated;
                     lastToolOk = r.ok;
                   });
  QObject::connect(&autoSess, &ChatSession::assistantFinished,
                   [&](int, bool aborted, bool) {
                     finished = true;
                     lastAborted = aborted;
                   });
  autoSess.send(QStringLiteral("파일 만들어줘"),
                QStringLiteral("파일 만들어줘"), {});
  CHECK(waitUntil([&]() { return finished; }, 4000));
  CHECK(!lastAborted && toolsAdded == 1 && toolsUpdated == 1 && lastToolOk);
  CHECK(readAll(root + "/out/a.txt") == QByteArray("auto 안녕 😀"));
  CHECK(env.sysPrompts.first().contains(QStringLiteral("Tool protocol")));
  CHECK(env.sysPrompts.first().contains(QStringLiteral("AUTO")));
  CHECK(env.server.requests.at(1).body.contains("도구 결과"));
  CHECK(autoSess.conversation().messages.size() == 2);
  CHECK(autoSess.conversation().messages.last().text ==
        QStringLiteral("파일 만들었어요"));

  // B) Confirm mode: nothing runs until approveTool(); then edit + backup.
  s.autoMode = false;
  ChatSession confirmSess(&client, &store);
  confirmSess.setSettings(&s);
  bool confirmNeeded = false;
  int edits = 0;
  finished = false;
  QObject::connect(&confirmSess, &ChatSession::toolAdded,
                   [&](int, const QString&, const QString&, bool confirm) {
                     confirmNeeded = confirm;
                   });
  QObject::connect(&confirmSess, &ChatSession::toolUpdated,
                   [&](int, const ToolResult&) { ++edits; });
  QObject::connect(&confirmSess, &ChatSession::assistantFinished,
                   [&](int, bool, bool) { finished = true; });
  confirmSess.send(QStringLiteral("고쳐줘"), QStringLiteral("고쳐줘"), {});
  CHECK(waitUntil([&]() { return confirmNeeded; }, 3000));
  pump(150);
  CHECK(edits == 0 && readAll(root + "/edit.txt") == "hello old\n");
  confirmSess.approveTool();
  CHECK(waitUntil([&]() { return finished; }, 4000));
  CHECK(edits == 1 && readAll(root + "/edit.txt") == "hello new\n");
  CHECK(!QDir(root + "/.qwen-backups").entryList(QDir::Files).isEmpty());

  // C) Reject: tool card cancelled, file untouched, turn ends aborted.
  ChatSession rejectSess(&client, &store);
  rejectSess.setSettings(&s);
  confirmNeeded = false;
  finished = false;
  lastAborted = false;
  edits = 0;
  QObject::connect(&rejectSess, &ChatSession::toolAdded,
                   [&](int, const QString&, const QString&, bool confirm) {
                     confirmNeeded = confirm;
                   });
  QObject::connect(&rejectSess, &ChatSession::toolUpdated,
                   [&](int, const ToolResult&) { ++edits; });
  QObject::connect(&rejectSess, &ChatSession::assistantFinished,
                   [&](int, bool aborted, bool) {
                     finished = true;
                     lastAborted = aborted;
                   });
  rejectSess.send(QStringLiteral("바꿔줘"), QStringLiteral("바꿔줘"), {});
  CHECK(waitUntil([&]() { return confirmNeeded; }, 3000));
  rejectSess.rejectTool();
  CHECK(waitUntil([&]() { return finished; }, 2000));
  CHECK(edits == 0 && lastAborted &&
        readAll(root + "/edit.txt") == "hello new\n");

  // D) Auto step cap: stops after maxAutoSteps and tells the user.
  s.autoMode = true;
  s.maxAutoSteps = 2;
  ChatSession capSess(&client, &store);
  capSess.setSettings(&s);
  QStringList notices;
  finished = false;
  QString finalText;
  QObject::connect(&capSess, &ChatSession::notice,
                   [&notices](const QString& t) { notices.append(t); });
  QObject::connect(&capSess, &ChatSession::assistantFinished,
                   [&](int, bool, bool) { finished = true; });
  QObject::connect(&capSess, &ChatSession::assistantSetText,
                   [&finalText](int, const QString& t) { finalText = t; });
  const int before = int(env.server.requests.size());
  capSess.send(QStringLiteral("계속"), QStringLiteral("계속"), {});
  CHECK(waitUntil([&]() { return finished; }, 5000));
  CHECK(int(env.server.requests.size()) - before == 2);
  bool capped = false;
  for (const QString& n : notices) {
    if (n.contains(QStringLiteral("최대 2스텝"))) {
      capped = true;
    }
  }
  CHECK(capped && finalText.contains(QStringLiteral("2스텝")));
  return finishTest("qwen_loop_tests");
}
