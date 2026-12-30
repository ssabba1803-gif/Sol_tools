#pragma once

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>

#include "Check.h"
#include "P1ToolsCases.h"
#include "agent/AgentGuard.h"
#include "agent/AgentTools.h"

inline void stabilityToolsCases() {
  QTemporaryDir tmp;
  QTemporaryDir outDir;
  CHECK(tmp.isValid() && outDir.isValid());
  const QString root = tmp.path();
  const QString out = outDir.path();
  auto writeFile = [](const QString& p, const QByteArray& d) {
    QFile f(p);
    if (f.open(QIODevice::WriteOnly)) f.write(d);
  };
  writeFile(root + "/a.txt", "old line\n");
  writeFile(out + "/evil.txt", "SECRETWORD outside\n");
  QFile::link(out + "/evil.txt", root + "/leak.txt");
  QFile::link(out + "/missing.txt", root + "/broken");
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

  // Preview and execution share the same argv parser.
  const ToolCall both = mkCall(
      "run", {{"program", "printf"}, {"args", QJsonArray{"%s"}},
              {"command", "echo ignored"}});
  CHECK(tools.preview(both) == QStringLiteral("실행 명령:\nprintf %s"));
  CHECK(tools.preview(mkCall("run", {{"command", "echo hi"}})) ==
        QStringLiteral("실행 명령:\necho hi"));

  // Broken symlinks and symlinks escaping the root are rejected.
  QString err;
#ifdef Q_OS_UNIX
  CHECK(guard::resolvePath(root, QStringLiteral("broken"), &err).isEmpty());
  CHECK(guard::resolvePath(root, QStringLiteral("leak.txt"), &err)
            .isEmpty());
#endif
  CHECK(!guard::resolvePath(root, QStringLiteral("a.txt"), &err).isEmpty());

  // Search never reads a symlink that points outside the root.
  CHECK(runWait(1, mkCall("search", {{"query", "SECRETWORD"}})));
  CHECK(last.ok && !last.output.contains(QStringLiteral("leak.txt")));
  CHECK(last.output.contains(QStringLiteral("검색 결과가 없습니다")));

  // Child environment is an allowlist: app secrets are not inherited.
  qputenv("QWEN_SECRET_LEAK_TEST", "leak-123");
  CHECK(runWait(2, mkCall("run", {{"command",
      "sh -c \"echo [${QWEN_SECRET_LEAK_TEST:-none}]\""}})));
  CHECK(last.ok && last.output.contains("none"));
  CHECK(!last.output.contains("leak-123"));

  // Process-group kill: background grandchildren die on timeout too.
  CHECK(runWait(3, mkCall("run", {{"command",
      "sh -c \"(sleep 1.5; touch marker.txt) & sleep 5\""},
      {"timeout_s", 1}})));
  CHECK(last.timedOut);
  pump(1200);
  CHECK(!QFile::exists(root + "/marker.txt"));

  // Undo refuses when the file changed after our edit; backup kept.
  CHECK(runWait(4, mkCall("edit_file", {{"path", "a.txt"},
                                        {"old", "old line"},
                                        {"new", "new line"}})));
  CHECK(last.ok);
  writeFile(root + "/a.txt", "external edit\n");
  QString msg;
  CHECK(!tools.undo(4, &msg));
  CHECK(msg.contains(QStringLiteral("백업 보존")));
  QFile cur(root + "/a.txt");
  CHECK(cur.open(QIODevice::ReadOnly));
  CHECK(cur.readAll() == QByteArray("external edit\n"));
}
