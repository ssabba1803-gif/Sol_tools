#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "agent/AgentGuard.h"
#include "agent/AgentProtocol.h"
#include "core/CommandPlanner.h"
#include "core/TextDecode.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir tmp, other;
  const QString root = tmp.path();
  QDir().mkpath(root + "/sub");

  // --- Path guard: traversal, absolute outside, NUL, symlink escape ---
  QString err; QString why;
  const QString rootA = QDir::cleanPath(root + "/a.txt");
  CHECK(guard::resolvePath(root, "a.txt", &err) == rootA);
  CHECK(guard::resolvePath(root, "sub/../b.txt", &err) ==
        QDir::cleanPath(root + "/b.txt"));
  CHECK(guard::resolvePath(root, "../escape.txt", &err).isEmpty());
  CHECK(err.contains(QStringLiteral("작업 폴더 밖")));
  CHECK(guard::resolvePath(root, "..", &err).isEmpty());
  CHECK(guard::resolvePath(root, "/etc/passwd", &err).isEmpty());
  CHECK(guard::resolvePath(root, "sub/../../x", &err).isEmpty());
  CHECK(guard::resolvePath(root, "/", &err).isEmpty());
  const QString nul = QStringLiteral("a") + QChar(0) + QStringLiteral("b");
  CHECK(guard::resolvePath(root, nul, &err).isEmpty());
  CHECK(guard::resolvePath(QString(), "a.txt", &err).isEmpty());
  QFile::link(other.path(), root + "/link");
  const QString linkPath = guard::resolvePath(root, "link/secret.txt", &err);
  CHECK(linkPath.isEmpty());

  // --- Command guard: destructive/open-doc commands are blocked ---
  CHECK(!guard::checkCommand({QStringLiteral("rm"),
                              QStringLiteral("-rf"),
                              QStringLiteral("/tmp/x")}, &why));
  CHECK(why.contains(QStringLiteral("강제 삭제")));
  CHECK(!guard::checkCommand({QStringLiteral("rm"), QStringLiteral("-fr"),
                              QStringLiteral("build")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("rm"), QStringLiteral("-r"),
                              QStringLiteral("-f"), QStringLiteral("x")},
                             &why));
  CHECK(guard::checkCommand({QStringLiteral("rm"), QStringLiteral("-r"),
                             QStringLiteral("build")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("bash"), QStringLiteral("-c"),
                              QStringLiteral("rm -rf /")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("sh"), QStringLiteral("-c"),
                              QStringLiteral("rm -r -f /")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("format"),
                              QStringLiteral("c:")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("mkfs.ext4"),
                              QStringLiteral("/dev/sda")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("taskkill"), QStringLiteral("/F"),
                              QStringLiteral("/IM"),
                              QStringLiteral("EXCEL.EXE")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("taskkill"), QStringLiteral("/F"),
                              QStringLiteral("/IM"),
                              QStringLiteral("powerpnt.exe")}, &why));
  CHECK(guard::checkCommand({QStringLiteral("taskkill"), QStringLiteral("/F"),
                             QStringLiteral("/IM"),
                             QStringLiteral("notepad.exe")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("shutdown"), QStringLiteral("-h"),
                              QStringLiteral("now")}, &why));
  CHECK(!guard::checkCommand({QStringLiteral("sudo"), QStringLiteral("ls")},
                             &why));
  CHECK(!guard::checkCommand({QStringLiteral("dd"), QStringLiteral("if=x"),
                              QStringLiteral("of=/dev/sda")}, &why));
  CHECK(guard::checkCommand({QStringLiteral("python3"),
                             QStringLiteral("gen.py")}, &why));
  CHECK(guard::checkCommand({QStringLiteral("make"),
                             QStringLiteral("run_sim")}, &why));
  CHECK(guard::checkCommand({QStringLiteral("ls"), QStringLiteral("-la")},
                            &why));
  CHECK(!guard::checkCommand({}, &why));

  // --- make interception: English prose must not trigger ---
  CHECK(!cmd::isMakeRequest(
      QStringLiteral("Please make a summary of this log")));
  CHECK(!cmd::isMakeRequest(QStringLiteral("make sure the file is saved")));
  CHECK(!cmd::isMakeRequest(
      QStringLiteral("can you make a table of the results?")));
  CHECK(!cmd::isMakeRequest(QStringLiteral("make it short")));
  CHECK(!cmd::isMakeRequest(
      QStringLiteral("summarize /home/sol/work/a and make a list")));
  CHECK(cmd::isMakeRequest(QStringLiteral("make 다시 돌려줘")));
  CHECK(cmd::isMakeRequest(QStringLiteral("여기서 make run_sim 해줘")));
  CHECK(cmd::isMakeRequest(QStringLiteral("make")));
  CHECK(cmd::isMakeRequest(
      QStringLiteral("run make in /home/sol/work/sim")));
  CHECK(cmd::isMakeRequest(QStringLiteral("Z:\\\\sim\\\\run1 make 다시 돌려줘")));
  CHECK(cmd::isMakeRequest(QStringLiteral("$ make run_sim")));
  CHECK(!cmd::isMakeRequest(QStringLiteral("makefile 좀 수정해줘")));

  // --- TextDecode: UTF-8/emoji preserved, CP949 fallback, broken bytes ---
  const QByteArray utf8 = QString::fromUtf8("한글 😀").toUtf8();
  CHECK(textx::isValidUtf8(utf8));
  CHECK(textx::decodeBytes(utf8) == QString::fromUtf8("한글 😀"));
  const unsigned char cp949[] = {0xBE, 0xC8, 0xB3, 0xE7};  // 안녕
  const QByteArray cp949Bytes(reinterpret_cast<const char*>(cp949), 4);
  CHECK(!textx::isValidUtf8(cp949Bytes));
  CHECK(textx::decodeBytes(cp949Bytes) == QStringLiteral("안녕"));
  const QByteArray broken("ok\xff\xfe\x80\x81", 6);
  CHECK(!textx::isValidUtf8(broken));
  CHECK(textx::decodeBytes(broken).contains(QStringLiteral("ok")));
  CHECK(!textx::decodeBytes(broken).isEmpty());

  // --- Tool protocol parsing: broken JSON / missing name / emoji args ---
  const QString good = QStringLiteral(
      "설명\n```tool\n{\"tool\":\"read_file\",\"path\":\"a.txt\"}\n```\n끝");
  const ToolCall c = agentp::parseToolCall(good);
  CHECK(c.valid && c.tool == QStringLiteral("read_file"));
  CHECK(c.args.value(QStringLiteral("path")).toString() ==
        QStringLiteral("a.txt"));
  CHECK(!agentp::stripToolBlock(good).contains(QStringLiteral("```tool")));
  const ToolCall bad =
      agentp::parseToolCall(QStringLiteral("```tool\n{not json}\n```"));
  CHECK(!bad.valid && !bad.error.isEmpty());
  const ToolCall noName =
      agentp::parseToolCall(QStringLiteral("```tool\n{\"path\":\"x\"}\n```"));
  CHECK(!noName.valid);
  CHECK(!agentp::parseToolCall(QStringLiteral("no block")).valid);
  const ToolCall emo = agentp::parseToolCall(QStringLiteral(
      "```tool\n{\"tool\":\"write_file\",\"path\":\"한글/😀.txt\","
      "\"content\":\"안녕\"}\n```"));
  CHECK(emo.valid);
  CHECK(emo.args.value(QStringLiteral("content")).toString() ==
        QStringLiteral("안녕"));

  // --- Token-saving output compression keeps errors + tail ---
  QString big;
  for (int i = 0; i < 3000; ++i) {
    big += QStringLiteral("INFO line %1 padding padding padding\n").arg(i);
  }
  big += QStringLiteral("ERROR: something broke 😀\n");
  big += QStringLiteral("tail line\n");
  const QString small = agentp::compressOutput(big, 1500);
  CHECK(small.size() <= 1700);
  CHECK(small.contains(QStringLiteral("ERROR: something broke")));
  CHECK(small.contains(QStringLiteral("tail line")));
  CHECK(agentp::compressOutput(QStringLiteral("short"), 100) ==
        QStringLiteral("short"));
  const QString em = QString::fromUtf8("😀");
  CHECK(agentp::safeLeft(em, 1).isEmpty());
  CHECK(agentp::safeLeft(em, 2) == em);

  return finishTest("qwen_guard_tests");
}
