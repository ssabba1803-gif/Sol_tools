#pragma once

#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "MockServer.h"
#include "core/ChatStore.h"
#include "core/Settings.h"
#include "net/ChatClient.h"
#include "session/ChatSession.h"

inline void sessionQueueAbort() {
  QTemporaryDir tmp;
  MockServer server;
  CHECK(server.start());
  int idx = 0;
  server.setHandler([&idx](QTcpSocket* sock, const MockRequest&) {
    if (idx++ == 0) {
      sock->write(okHeader("text/event-stream"));
      sock->write(sseEvent(QStringLiteral(
          "```tool\n{\"tool\":\"run\",\"command\":\"sleep 5\"}\n```")));
      sock->write("data: [DONE]\n\n");
      sock->disconnectFromHost();
      return;
    }
    streamPieces(sock, {QStringLiteral("after-"),
                        QStringLiteral("turn")}, 15);
  });
  ChatStore store(tmp.path() + "/chats");
  ChatClient client;
  AppSettings s;
  s.baseUrl = server.baseUrl();
  s.autoMode = true;
  s.maxAutoSteps = 4;
  s.workDir = tmp.path();
  ChatSession session(&client, &store);
  session.setSettings(&s);
  int toolsAdded = 0;
  int toolsDone = 0;
  bool toolCancelled = false;
  QVector<int> finishedIds;
  QObject::connect(&session, &ChatSession::toolAdded,
                   [&](int, const QString&, const QString&, bool) {
                     ++toolsAdded;
                   });
  QObject::connect(&session, &ChatSession::toolUpdated,
                   [&](int, const ToolResult& r) {
                     ++toolsDone;
                     toolCancelled = r.cancelled;
                   });
  QObject::connect(&session, &ChatSession::assistantFinished,
                   [&](int id, bool, bool) { finishedIds.append(id); });
  session.send(QStringLiteral("one"), QStringLiteral("one"), {});
  CHECK(waitUntil([&]() { return toolsAdded == 1; }, 3000));
  pump(150);
  session.send(QStringLiteral("two queued"), QStringLiteral("two queued"),
               {});
  CHECK(session.queueSize() == 1);
  session.stop();
  CHECK(waitUntil([&]() { return finishedIds.size() >= 2; }, 6000));
  CHECK(toolsDone == 1 && toolCancelled);
  CHECK(finishedIds.at(0) != finishedIds.at(1));
  CHECK(!session.isStreaming() && session.queueSize() == 0);
  CHECK(server.requests.size() == 2);
  CHECK(session.conversation().messages.last().text ==
        QStringLiteral("after-turn"));
  // New conversation while a tool runs: abort silently, queue cleared.
  idx = 0;
  session.send(QStringLiteral("three"), QStringLiteral("three"), {});
  CHECK(waitUntil([&]() { return toolsAdded == 2; }, 3000));
  session.send(QStringLiteral("drop me"), QStringLiteral("drop me"), {});
  session.newConversation();
  CHECK(session.conversation().isEmpty() && session.queueSize() == 0);
  CHECK(!session.isStreaming());
}

inline void storeFailureNotice() {
  QTemporaryDir tmp;
  QFile blocker(tmp.path() + "/blocker");
  CHECK(blocker.open(QIODevice::WriteOnly));
  blocker.write("x");
  blocker.close();
  ChatStore store(tmp.path() + "/blocker/chats");
  MockServer server;
  CHECK(server.start());
  server.setHandler([](QTcpSocket* sock, const MockRequest&) {
    streamPieces(sock, {QStringLiteral("ok")}, 10);
  });
  ChatClient client;
  AppSettings s;
  s.baseUrl = server.baseUrl();
  ChatSession session(&client, &store);
  session.setSettings(&s);
  QStringList notices;
  bool finished = false;
  QObject::connect(&session, &ChatSession::notice,
                   [&notices](const QString& t) { notices.append(t); });
  QObject::connect(&session, &ChatSession::assistantFinished,
                   [&finished](int, bool, bool) { finished = true; });
  session.send(QStringLiteral("hi"), QStringLiteral("hi"), {});
  CHECK(waitUntil([&]() { return finished; }, 4000));
  bool seen = false;
  for (const QString& n : notices) {
    if (n.contains(QStringLiteral("저장하지 못했"))) {
      seen = true;
    }
  }
  CHECK(seen);
}
