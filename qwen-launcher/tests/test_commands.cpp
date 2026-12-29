#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "core/CommandPlanner.h"
#include "core/PathMapper.h"
#include "run/RunProcess.h"
static void writeMakefile(const QString& dir) {
  QFile f(QDir(dir).filePath(QStringLiteral("Makefile")));
  if (!f.open(QIODevice::WriteOnly)) {
    return;
  }
  f.write("all:\n\t@echo hello-make\n"
          "run_sim:\n\t@echo SIM-OK\n"
          "fail:\n\t@echo \"ERROR: boom\" >&2\n\t@exit 2\n"
          "slow:\n\t@echo start-slow\n\t@sleep 5\n");
}
int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  // Path mapping (Windows/UNC -> Linux).
  CHECK(paths::mapToLinux(QStringLiteral("Z:\\sim\\run1"),
                          QStringLiteral("Z:\\ -> /home/sol/work/")) ==
        QStringLiteral("/home/sol/work/sim/run1"));
  CHECK(paths::mapToLinux(QStringLiteral("Z:/sim/run1"),
                          QStringLiteral("Z:\\ -> /home/sol/work/")) ==
        QStringLiteral("/home/sol/work/sim/run1"));
  CHECK(paths::mapToLinux(QStringLiteral("Z:\\sim\\run1"),
                          QStringLiteral("Z:\\ -> /home/sol/work")) ==
        QStringLiteral("/home/sol/work/sim/run1"));
  CHECK(paths::mapToLinux(QStringLiteral("\\\\srv\\share\\run1"),
                          QStringLiteral("\\\\srv\\share\\ -> /mnt/s/")) ==
        QStringLiteral("/mnt/s/run1"));
  CHECK(paths::mapToLinux(QStringLiteral("/home/sol/work/x"), QString()) ==
        QStringLiteral("/home/sol/work/x"));
  CHECK(paths::mapToLinux(QStringLiteral("Z:\\sim"),
                          QStringLiteral("Y:\\ -> /data/")).isEmpty());
  CHECK(paths::mapToLinux(QStringLiteral("Z:\\sim"), QString()).isEmpty());
  // make request detection + target.
  CHECK(cmd::isMakeRequest(QStringLiteral("make 다시 돌려줘")));
  CHECK(cmd::isMakeRequest(QStringLiteral("여기서 make run_sim 해줘")));
  CHECK(cmd::isMakeRequest(QStringLiteral("make")));
  CHECK(!cmd::isMakeRequest(QStringLiteral("makefile 좀 수정해줘")));
  CHECK(!cmd::isMakeRequest(QStringLiteral("로그만 분석해줘")));
  CHECK(cmd::extractTarget(QStringLiteral("make run_sim 다시")) ==
        QStringLiteral("run_sim"));
  CHECK(cmd::extractTarget(QStringLiteral("make 다시")).isEmpty());
  CHECK(cmd::extractTarget(QStringLiteral("make -j4")).isEmpty());
  // Local plan.
  QTemporaryDir tmp;
  writeMakefile(tmp.path());
  CommandPlan lp =
      cmd::planMake(tmp.path(), QStringLiteral("make run_sim 다시"), {}, {});
  CHECK(lp.isMake && lp.valid && lp.target == QStringLiteral("run_sim"));
  CHECK(lp.program == QStringLiteral("make"));
  CHECK(lp.args == QStringList{QStringLiteral("run_sim")});
  CHECK(lp.workDir == QDir(tmp.path()).absolutePath());
  CHECK(lp.display.contains(QStringLiteral("make run_sim")));
  const CommandPlan bad =
      cmd::planMake(tmp.path() + "/nope", QStringLiteral("make"), {}, {});
  CHECK(!bad.valid &&
        bad.error.contains(QStringLiteral("존재하지 않습니다")));
  const CommandPlan noPath = cmd::planMake({}, QStringLiteral("make"), {}, {});
  CHECK(!noPath.valid && noPath.error.contains(QStringLiteral("경로")));
  // SSH plan with path mapping.
  const CommandPlan sp = cmd::planMake(
      QStringLiteral("Z:\\sim\\run1"),
      QStringLiteral("make run_sim 다시 돌려줘"),
      QStringLiteral("sol@10.0.0.5"),
      QStringLiteral("Z:\\ -> /home/sol/work/"));
  CHECK(sp.valid && sp.program == QStringLiteral("ssh"));
  CHECK(sp.remoteDir == QStringLiteral("/home/sol/work/sim/run1"));
  CHECK(sp.args.size() == 7);
  CHECK(sp.args.at(1) == QStringLiteral("BatchMode=yes"));
  CHECK(sp.args.at(5) == QStringLiteral("sol@10.0.0.5"));
  CHECK(sp.args.at(6) ==
        QStringLiteral("cd '/home/sol/work/sim/run1' && make run_sim"));
  CHECK(sp.display == QStringLiteral("ssh sol@10.0.0.5 \"cd "
        "'/home/sol/work/sim/run1' && make run_sim\""));
  const CommandPlan spNoMap = cmd::planMake(
      QStringLiteral("Z:\\sim\\run1"), QStringLiteral("make"),
      QStringLiteral("sol@10.0.0.5"), {});
  CHECK(!spNoMap.valid);
  CHECK(spNoMap.error.contains(QStringLiteral("경로 매핑")));
  // RunProcess: successful make with live output.
  RunProcess rp;
  QString out;
  int exitCode = -999;
  int finishedCount = 0;
  bool wasAborted = false;
  QObject::connect(&rp, &RunProcess::output, [&out](const QString& c) {
    out += c;
  });
  QObject::connect(&rp, &RunProcess::finished,
                   [&](int code, bool aborted) {
                     exitCode = code;
                     wasAborted = aborted;
                     ++finishedCount;
                   });
  rp.startPlan(lp);
  CHECK(waitUntil([&]() { return finishedCount > 0; }, 5000));
  CHECK(exitCode == 0);
  CHECK(!wasAborted);
  CHECK(out.contains(QStringLiteral("SIM-OK")));
  // Failure exit code + error line available for extraction.
  RunProcess fp;
  QString fout;
  int fcode = -999;
  int fcount = 0;
  QObject::connect(&fp, &RunProcess::output, [&fout](const QString& c) {
    fout += c;
  });
  QObject::connect(&fp, &RunProcess::finished, [&](int code, bool) {
    fcode = code;
    ++fcount;
  });
  fp.startPlan(cmd::planMake(tmp.path(), QStringLiteral("make fail"), {},
                             {}));
  CHECK(waitUntil([&]() { return fcount > 0; }, 5000));
  CHECK(fcode == 2);
  CHECK(fout.contains(QStringLiteral("ERROR: boom")));
  // Stop a long running make.
  RunProcess sp2;
  QString sout;
  int scount = 0;
  bool saborted = false;
  QObject::connect(&sp2, &RunProcess::output, [&sout](const QString& c) {
    sout += c;
  });
  QObject::connect(&sp2, &RunProcess::finished, [&](int, bool ab) {
    saborted = ab;
    ++scount;
  });
  sp2.startPlan(cmd::planMake(tmp.path(), QStringLiteral("make slow"), {},
                              {}));
  CHECK(waitUntil([&]() { return sout.contains(QStringLiteral("start-slow")); },
                  5000));
  sp2.stop();
  CHECK(waitUntil([&]() { return scount > 0; }, 4000));
  CHECK(saborted);
  CHECK(!sp2.isRunning());

  return finishTest("sol_commands_tests");
}
