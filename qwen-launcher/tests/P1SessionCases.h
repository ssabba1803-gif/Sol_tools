#pragma once

#include <QTemporaryDir>

#include "Check.h"
#include "MockServer.h"
#include "core/ChatStore.h"
#include "core/Settings.h"
#include "net/ChatClient.h"
#include "session/ChatSession.h"

inline void sessionDeleteCases() {
  QTemporaryDir tmp;
  MockServer server;
  CHECK(server.start());
  server.setHandler([](QTcpSocket* sock, const MockRequest&) {
    streamPieces(sock, {QStringLiteral("part1"), QStringLiteral("part2")},
                 150);
  });
  ChatStore store(tmp.path() + "/chats");
  ChatClient client;
  AppSettings s;
  s.baseUrl = server.baseUrl();
  ChatSession session(&client, &store);
  session.setSettings(&s);
  int finished = 0;
  QObject::connect(&session, &ChatSession::assistantFinished,
                   [&](int, bool, bool) { ++finished; });
  session.send(QStringLiteral("hi"), QStringLiteral("hi"), {});
  CHECK(waitUntil([&]() { return session.isStreaming(); }, 2000));
  pump(220);  // first delta arrived, stream still open
  const QString cid = session.conversation().id;
  CHECK(!cid.isEmpty());
  session.discardConversation(cid);
  store.remove(cid);
  CHECK(!session.isStreaming());
  pump(500);  // late SSE data must not re-create the deleted conversation
  CHECK(finished == 0);
  CHECK(store.load(cid).id.isEmpty());
  CHECK(store.list().isEmpty());
  CHECK(session.conversation().isEmpty());
}
