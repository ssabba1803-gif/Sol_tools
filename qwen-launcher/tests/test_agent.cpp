#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>

#include "Check.h"
#include "agent/AgentTools.h"

static ToolCall call(const QString& tool, const QJsonObject& args) {
  ToolCall c;
  c.valid = true;
  c.tool = tool;
  c.args = args;
  return c;
}

static QByteArray readAll(const QString& path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return QByteArray();
  }
  return f.readAll();
}

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir tmp;
  const QString root = tmp.path();
  auto writeFile = [](const QString& p, const QByteArray& d) {
    QFile f(p);
    if (f.open(QIODevice::WriteOnly)) {
      f.write(d);
    }
  };
  writeFile(root + "/Makefile",
            "run_sim:\n\t@echo SIM-OK\n"
            "fail:\n\t@echo \"ERROR: boom\" >&2\n\t@exit 2\n");
  writeFile(root + "/src.txt", "line1\nold_value = 1\nline3\n");

  AgentTools tools;
  tools.setRoot(root);
  int count = 0;
  int lastId = -1;
  ToolResult last;
  QObject::connect(&tools, &AgentTools::finished,
                   [&](int id, const ToolResult& r) {
                     lastId = id;
                     last = r;
                     ++count;
                   });
  auto runWait = [&](int id, const ToolCall& c, int ms = 5000) {
    const int before = count;
    tools.run(id, c);
    return waitUntil([&]() { return count > before && lastId == id; }, ms);
  };

  // read_file / traversal / list_dir / search
  CHECK(runWait(1, call("read_file", {{"path", "src.txt"}})));
  CHECK(last.ok && last.output.contains("old_value"));
  CHECK(runWait(2, call("read_file", {{"path", "../etc/passwd"}})));
  CHECK(!last.ok && last.output.contains("작업 폴더 밖"));
  CHECK(runWait(3, call("read_file", {{"path", "/etc/passwd"}})));
  CHECK(!last.ok);
  CHECK(runWait(4, call("list_dir", {{"path", "."}})));
  CHECK(last.ok && last.output.contains("Makefile"));
  CHECK(runWait(5, call("search", {{"query", "old_value"}})));
  CHECK(last.ok && last.output.contains("src.txt:2"));
  CHECK(tools.preview(call("edit_file",
                           {{"path", "src.txt"},
                            {"old", "old_value = 1"},
                            {"new", "new_value = 2"}}))
            .contains("old_value"));
  CHECK(tools.preview(call("run", {{"command", "python3 x.py"}}))
            .contains("python3 x.py"));

  // edit_file -> .bak backup -> undo restores original
  CHECK(runWait(6, call("edit_file", {{"path", "src.txt"},
                                      {"old", "old_value = 1"},
                                      {"new", "new_value = 2"}})));
  CHECK(last.ok && last.canUndo && last.changedFiles ==
                                      QStringList{"src.txt"});
  CHECK(readAll(root + "/src.txt").contains("new_value = 2"));
  CHECK(!QDir(root + "/.qwen-backups").entryList(QDir::Files).isEmpty());
  QString msg;
  CHECK(tools.undo(6, &msg));
  CHECK(readAll(root + "/src.txt").contains("old_value = 1"));
  CHECK(QDir(root + "/.qwen-backups").entryList(QDir::Files).isEmpty());
  CHECK(!tools.undo(6, &msg));

  // edit with ambiguous old text -> refused, file untouched
  writeFile(root + "/dup.txt", "x x\n");
  CHECK(runWait(7, call("edit_file", {{"path", "dup.txt"},
                                      {"old", "x"},
                                      {"new", "y"}})));
  CHECK(!last.ok && last.output.contains("일치"));
  CHECK(readAll(root + "/dup.txt") == "x x\n");

  // write_file new file + undo deletes it; overwrite keeps backup
  CHECK(runWait(8, call("write_file", {{"path", "created.txt"},
                                       {"content", "hello 🌍"}})));
  CHECK(last.ok && !last.canUndo);
  CHECK(readAll(root + "/created.txt") == QByteArray("hello 🌍"));
  CHECK(tools.undo(8, &msg));
  CHECK(!QFile::exists(root + "/created.txt"));
  CHECK(runWait(9, call("write_file", {{"path", "src.txt"},
                                       {"content", "replaced\n"}})));
  CHECK(last.ok && last.canUndo);
  CHECK(tools.undo(9, &msg));
  CHECK(readAll(root + "/src.txt").contains("old_value = 1"));

  // run: blocked destructive command never starts
  CHECK(runWait(10, call("run", {{"command", "rm -rf /"}})));
  CHECK(!last.ok && last.blocked && last.output.contains("차단"));
  // run: Python output with Korean + emoji preserved
  CHECK(runWait(11, call("run", {{"command",
                                  "python3 -c \"print('안녕 😀')\""}})));
  CHECK(last.ok && last.output.contains(QString::fromUtf8("안녕 😀")));
  // run: infinite loop is killed by timeout, no leak
  CHECK(runWait(12, call("run", {{"program", "sh"},
                                 {"args", QJsonArray{"-c",
                                     "while true; do :; done"}},
                                 {"timeout_s", 1}}),
                5000));
  CHECK(last.timedOut && !last.ok && last.output.contains("시간 초과"));
  CHECK(!tools.isBusy());
  // run: cancel a long-running process
  const int before13 = count;
  tools.run(13, call("run", {{"command", "sleep 10"}}));
  CHECK(tools.isBusy());
  pump(120);
  tools.cancel();
  CHECK(waitUntil([&]() {
    return count > before13 && lastId == 13 && last.cancelled;
  }, 5000));
  CHECK(!last.ok && !tools.isBusy());
  // run_make: success + failure error excerpt
  CHECK(runWait(14, call("run_make", {{"target", "run_sim"}})));
  CHECK(last.ok && last.output.contains("SIM-OK"));
  CHECK(runWait(15, call("run_make", {{"target", "fail"}})));
  CHECK(!last.ok && last.compressed.contains("ERROR: boom"));
  // unknown tool
  CHECK(runWait(16, call("nope", {})));
  CHECK(!last.ok && last.output.contains("알 수 없는"));

  return finishTest("qwen_agent_tests");
}
