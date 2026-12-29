#pragma once

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include "Check.h"
#include "MockServer.h"
#include "core/Settings.h"

inline void sendToolBlock(QTcpSocket* sock, const QString& json) {
  sock->write(okHeader("text/event-stream"));
  sock->write(sseEvent(QStringLiteral("```tool\n") + json +
                       QStringLiteral("\n```")));
  sock->write("data: [DONE]\n\n");
  sock->disconnectFromHost();
}

inline QByteArray readAll(const QString& path) {
  QFile f(path);
  return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// Scripted Qwen server: req0 write_file, req1 answer, req2 edit_file,
// req3 answer, req4 edit_file, req5..6 run echo, later plain answer.
struct LoopEnv {
  QTemporaryDir tmp;
  MockServer server;
  int idx = 0;
  QStringList sysPrompts;

  bool start() {
    QDir().mkpath(tmp.path() + "/out");
    QFile f0(tmp.path() + "/edit.txt");
    if (!f0.open(QIODevice::WriteOnly)) {
      return false;
    }
    f0.write("hello old\n");
    f0.close();
    server.setHandler([this](QTcpSocket* sock, const MockRequest& req) {
      const QJsonObject body = QJsonDocument::fromJson(req.body).object();
      sysPrompts << body.value(QStringLiteral("messages"))
                        .toArray()
                        .at(0)
                        .toObject()
                        .value(QStringLiteral("content"))
                        .toString();
      const int i = idx++;
      if (i == 0) {
        sendToolBlock(sock, QStringLiteral(
            "{\"tool\":\"write_file\",\"path\":\"out/a.txt\","
            "\"content\":\"auto 안녕 😀\"}"));
        return;
      }
      if (i == 1) {
        streamPieces(sock, {QStringLiteral("파일 만들었어요")}, 10);
        return;
      }
      if (i == 2) {
        sendToolBlock(sock, QStringLiteral(
            "{\"tool\":\"edit_file\",\"path\":\"edit.txt\","
            "\"old\":\"hello old\",\"new\":\"hello new\"}"));
        return;
      }
      if (i == 3) {
        streamPieces(sock, {QStringLiteral("수정 완료")}, 10);
        return;
      }
      if (i == 4) {
        sendToolBlock(sock, QStringLiteral(
            "{\"tool\":\"edit_file\",\"path\":\"edit.txt\","
            "\"old\":\"hello new\",\"new\":\"zzz\"}"));
        return;
      }
      if (i == 5 || i == 6) {
        sendToolBlock(sock, QStringLiteral(
            "{\"tool\":\"run\",\"command\":\"echo step\"}"));
        return;
      }
      streamPieces(sock, {QStringLiteral("끝")}, 10);
    });
    return server.start();
  }

  AppSettings settings(bool autoMode, int steps) const {
    AppSettings s;
    s.baseUrl = server.baseUrl();
    s.autoMode = autoMode;
    s.maxAutoSteps = steps;
    s.workDir = tmp.path();
    return s;
  }
};
