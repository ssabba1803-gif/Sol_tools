#pragma once

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>

#include "Check.h"
#include "agent/AgentTools.h"

inline ToolCall mkCall(const QString& tool, const QJsonObject& args) {
  ToolCall c;
  c.valid = true;
  c.tool = tool;
  c.args = args;
  return c;
}

inline QByteArray readAllFile(const QString& path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return QByteArray();
  }
  return f.readAll();
}

inline void toolsP1Cases() {
  QTemporaryDir tmp;
  const QString root = tmp.path();
  auto writeFile = [](const QString& p, const QByteArray& d) {
    QFile f(p);
    if (f.open(QIODevice::WriteOnly)) {
      f.write(d);
    }
  };
  writeFile(root + "/a.txt", "old line\n");
  writeFile(root + "/a.txt.bak", "USER-BAK\n");
  AgentTools tools;
  tools.setRoot(root);
  int count = 0;
  ToolResult last;
  QObject::connect(&tools, &AgentTools::finished,
                   [&](int, const ToolResult& r) {
                     last = r;
                     ++count;
                   });
  auto runWait = [&](int id, const ToolCall& c, int ms = 5000) {
    const int before = count;
    tools.run(id, c);
    return waitUntil([&]() { return count > before; }, ms);
  };

  // --- run_make: Windows path in local mode goes through resolvePath ---
  CHECK(runWait(1, mkCall("run_make", {{"path", "C:/Windows/System32"},
                                       {"target", "x"}})));
  CHECK(!last.ok);
#ifdef Q_OS_WIN
  CHECK(last.output.contains(QStringLiteral("작업 폴더 밖")));
#else
  CHECK(last.output.contains(root));
#endif

  // --- undo/backup: user .bak preserved, dedicated backup dir used ---
  CHECK(runWait(2, mkCall("edit_file", {{"path", "a.txt"},
                                        {"old", "old line"},
                                        {"new", "new line"}})));
  CHECK(last.ok && last.canUndo);
  CHECK(readAllFile(root + "/a.txt") == QByteArray("new line\n"));
  CHECK(readAllFile(root + "/a.txt.bak") == QByteArray("USER-BAK\n"));
  const QString bakDir = root + "/.qwen-backups";
  const QStringList baks = QDir(bakDir).entryList(QDir::Files);
  CHECK(baks.size() == 1);
  CHECK(readAllFile(bakDir + "/" + baks.value(0)) == QByteArray("old line\n"));
  QString msg;
  CHECK(tools.undo(2, &msg));
  CHECK(readAllFile(root + "/a.txt") == QByteArray("old line\n"));
  CHECK(readAllFile(root + "/a.txt.bak") == QByteArray("USER-BAK\n"));
  CHECK(QDir(bakDir).entryList(QDir::Files).isEmpty());

  // --- failed undo (copy fails) must keep the backup ---
  CHECK(runWait(3, mkCall("edit_file", {{"path", "a.txt"},
                                        {"old", "old line"},
                                        {"new", "changed"}})));
  CHECK(last.ok);
  CHECK(QFile::remove(root + "/a.txt"));
  CHECK(QDir(root).mkpath("a.txt"));  // a directory now blocks restore
  CHECK(!tools.undo(3, &msg));
  CHECK(msg.contains(QStringLiteral("백업 보존")));
  const QStringList kept = QDir(bakDir).entryList(QDir::Files);
  CHECK(kept.size() == 1);
  CHECK(readAllFile(bakDir + "/" + kept.value(0)) ==
        QByteArray("old line\n"));
  QDir(root).rmdir("a.txt");

  // --- autoMode blocks shell/interpreters through the run tool ---
  tools.setAutoMode(true);
  CHECK(runWait(4, mkCall("run", {{"command",
                                   "bash -c \"echo hi\""}})));
  CHECK(!last.ok && last.blocked);
  CHECK(last.output.contains(QStringLiteral("차단")));
  CHECK(last.output.contains(QStringLiteral("자동")));
  tools.setAutoMode(false);
  // Confirm mode still blocks a destructive pattern hidden in sh -c.
  CHECK(runWait(5, mkCall("run", {{"command",
                                   "sh -c \"rm -rf build\""}})));
  CHECK(!last.ok && last.blocked);

  // --- killSoon timer from job A must not kill the next job B ---
  writeFile(root + "/Makefile", "all:\n\t@echo OK\n");
  CHECK(runWait(6, mkCall("run", {{"program", "sleep"},
                                  {"args", QJsonArray{"1.3"}},
                                  {"timeout_s", 1}}),
                5000));
  CHECK(last.timedOut);
  CHECK(runWait(7, mkCall("run", {{"program", "sh"},
                                  {"args", QJsonArray{
                                      "-c", "sleep 0.6; echo B-ALIVE"}},
                                  {"timeout_s", 5}}),
                5000));
  CHECK(last.ok && last.output.contains("B-ALIVE") && !last.timedOut);
}
