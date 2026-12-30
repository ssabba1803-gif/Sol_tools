#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include "Check.h"
#include "MockServer.h"
#include "core/ChatStore.h"
#include "core/Settings.h"
#include "net/ChatClient.h"
#include "session/ChatSession.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  MockServer server;
  CHECK(server.start());
  int reqIdx = 0;
  server.setHandler([&reqIdx](QTcpSocket* sock, const MockRequest&) {
    const int i = reqIdx++;
    if (i == 0 || i == 2) {
      streamPieces(sock, {QStringLiteral("first-"), QStringLiteral("reply")},
                   150);
      return;
    }
    streamPieces(sock, {QStringLiteral("next-"), QStringLiteral("reply")},
                 25);
  });

  QTemporaryDir tmp;
  ChatStore store(tmp.path() + "/chats");
  ChatClient client;
  AppSettings s;
  s.baseUrl = server.baseUrl();
  s.apiKey = QStringLiteral("k");
  s.maxHistoryTurns = 6;
  ChatSession session(&client, &store);
  session.setSettings(&s);

  QVector<int> userIds;
  QVector<bool> queuedFlags;
  QVector<int> started;
  QVector<QPair<int, bool>> finished;
  QStringList errors;
  QString partialDelta;
  QObject::connect(&session, &ChatSession::userAdded,
                   [&](int id, const QString&, const QStringList&, bool q) {
                     userIds.append(id);
                     queuedFlags.append(q);
                   });
  QObject::connect(&session, &ChatSession::assistantStarted,
                   [&](int id) { started.append(id); });
  QObject::connect(&session, &ChatSession::assistantFinished,
                   [&](int id, bool aborted, bool) {
                     finished.append({id, aborted});
                   });
  QObject::connect(&session, &ChatSession::assistantError,
                   [&](int, const QString& m) { errors.append(m); });
  QObject::connect(&session, &ChatSession::assistantDelta,
                   [&](int, const QString& t) { partialDelta += t; });

  // 1) Send, then queue a second message while the first is streaming.
  session.send(QStringLiteral("first message"),
               QStringLiteral("first message"), {});
  CHECK(waitUntil([&]() { return started.size() == 1; }));
  CHECK(queuedFlags.size() == 1);
  CHECK(queuedFlags.at(0) == false);
  session.send(QStringLiteral("second queued"),
               QStringLiteral("second queued"), {});
  CHECK(queuedFlags.size() == 2);
  CHECK(queuedFlags.at(1) == true);
  CHECK(session.queueSize() == 1);
  CHECK(waitUntil([&]() { return server.requests.size() == 1; }));
  CHECK(waitUntil([&]() { return finished.size() == 2; }, 5000));
  CHECK(server.requests.size() == 2);
  CHECK(started.size() == 2);
  CHECK(started.at(0) != started.at(1));
  CHECK(session.queueSize() == 0);
  CHECK(!session.isStreaming());
  CHECK(errors.isEmpty());

  // History order: user1, assistant1, user2, assistant2.
  const QVector<ChatMessage>& msgs = session.conversation().messages;
  CHECK(msgs.size() == 4);
  CHECK(msgs.at(0).text == QStringLiteral("first message"));
  CHECK(msgs.at(1).role == QStringLiteral("assistant"));
  CHECK(msgs.at(1).text == QStringLiteral("first-reply"));
  CHECK(msgs.at(2).text == QStringLiteral("second queued"));
  CHECK(msgs.at(3).text == QStringLiteral("next-reply"));
  CHECK(userIds.size() == 2);
  // Second request carries system + user1 + assistant1 + user2.
  const QJsonObject body2 =
      QJsonDocument::fromJson(server.requests.at(1).body).object();
  CHECK(body2.value("messages").toArray().size() == 4);

  // JSON save / restore of the conversation.
  const QString cid = session.conversation().id;
  CHECK(!cid.isEmpty());
  CHECK(store.list().size() == 1);
  const Conversation loaded = store.load(cid);
  CHECK(loaded.messages.size() == 4);
  CHECK(loaded.messages.at(1).text == QStringLiteral("first-reply"));
  CHECK(loaded.title == QStringLiteral("first message"));

  // 2) Abort mid-stream while another message is queued: the queued
  //    message must still be processed right after the abort.
  partialDelta.clear();
  session.send(QStringLiteral("third slow"), QStringLiteral("third slow"),
               {});
  CHECK(waitUntil([&]() { return started.size() == 3; }));
  session.send(QStringLiteral("fourth queued"),
               QStringLiteral("fourth queued"), {});
  CHECK(session.queueSize() == 1);
  CHECK(waitUntil([&]() { return !partialDelta.isEmpty(); }, 3000));
  session.stop();
  CHECK(waitUntil([&]() { return finished.size() >= 3; }, 3000));
  CHECK(finished.at(2).second == true);  // aborted
  CHECK(waitUntil([&]() { return finished.size() == 4; }, 5000));
  CHECK(finished.at(3).second == false);
  CHECK(started.size() == 4);
  CHECK(server.requests.size() == 4);
  CHECK(store.load(cid).messages.size() == 8);  // partial + fourth pair
  CHECK(store.load(cid).messages.last().text == QStringLiteral("next-reply"));

  // 3) New conversation resets state; previous history stays on disk.
  session.newConversation();
  CHECK(session.conversation().isEmpty());
  CHECK(session.queueSize() == 0);
  CHECK(!session.isStreaming());
  CHECK(store.list().size() == 1);
  CHECK(session.loadConversation(cid));
  CHECK(session.conversation().messages.size() == 8);

  return finishTest("sol_session_tests");
}
