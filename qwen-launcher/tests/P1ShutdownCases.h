#pragma once

#include <QDir>
#include <QTemporaryDir>

#include "Check.h"
#include "MockServer.h"
#include "core/ChatStore.h"
#include "core/Settings.h"
#include "net/ChatClient.h"
#include "session/ChatSession.h"
#include "ui/MainWindow.h"

inline void uiShutdownCases() {
  // 1) close + delete window while SSE streaming is in flight.
  {
    QTemporaryDir tmp;
    MockServer server;
    CHECK(server.start());
    server.setHandler([](QTcpSocket* sock, const MockRequest&) {
      streamPieces(sock, {QStringLiteral("a"), QStringLiteral("b"),
                          QStringLiteral("c")}, 60);
    });
    AppSettings s;
    s.baseUrl = server.baseUrl();
    s.save(QDir(tmp.path()).filePath(QStringLiteral("settings.ini")));
    auto* w = new MainWindow(tmp.path());
    w->show();
    w->session()->send(QStringLiteral("hi"), QStringLiteral("hi"), {});
    CHECK(waitUntil([&]() { return w->client()->isStreaming(); }, 3000));
    pump(90);
    w->close();
    delete w;
    pump(300);
    CHECK(true);
  }
  // 2) close + delete while a tool process (sleep) is running.
  {
    QTemporaryDir tmp;
    MockServer server;
    CHECK(server.start());
    server.setHandler([](QTcpSocket* sock, const MockRequest&) {
      sock->write(okHeader("text/event-stream"));
      sock->write(sseEvent(QStringLiteral(
          "```tool\n{\"tool\":\"run\",\"program\":\"sleep\","
          "\"args\":[\"10\"]}\n```")));
      sock->write("data: [DONE]\n\n");
      sock->disconnectFromHost();
    });
    AppSettings s;
    s.baseUrl = server.baseUrl();
    s.autoMode = true;
    s.workDir = tmp.path();
    s.save(QDir(tmp.path()).filePath(QStringLiteral("settings.ini")));
    auto* w = new MainWindow(tmp.path());
    bool toolStarted = false;
    QObject::connect(w->session(), &ChatSession::toolAdded,
                     [&](int, const QString&, const QString&, bool) {
                       toolStarted = true;
                     });
    w->session()->send(QStringLiteral("go"), QStringLiteral("go"), {});
    CHECK(waitUntil([&]() { return toolStarted; }, 3000));
    pump(120);
    w->close();
    delete w;
    pump(200);
    CHECK(true);
  }
  // 3) deleting the streaming conversation must not resurrect it.
  {
    QTemporaryDir tmp;
    MockServer server;
    CHECK(server.start());
    server.setHandler([](QTcpSocket* sock, const MockRequest&) {
      streamPieces(sock, {QStringLiteral("x"), QStringLiteral("y")}, 120);
    });
    AppSettings s;
    s.baseUrl = server.baseUrl();
    s.save(QDir(tmp.path()).filePath(QStringLiteral("settings.ini")));
    auto* w = new MainWindow(tmp.path());
    w->session()->send(QStringLiteral("hello"),
                       QStringLiteral("hello"), {});
    CHECK(waitUntil([&]() { return w->session()->isStreaming(); }, 3000));
    pump(160);
    const QString cid = w->session()->conversation().id;
    CHECK(!cid.isEmpty());
    CHECK(QMetaObject::invokeMethod(w, "onConversationDelete",
                                    Q_ARG(QString, cid)));
    CHECK(!w->session()->isStreaming());
    pump(400);
    CHECK(w->store()->list().isEmpty());
    CHECK(w->session()->conversation().isEmpty());
    delete w;
    pump(100);
  }
}
