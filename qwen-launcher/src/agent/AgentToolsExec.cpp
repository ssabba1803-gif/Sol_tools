#include "agent/AgentTools.h"

#include <QJsonArray>

#include "agent/AgentGuard.h"
#include "agent/AgentProtocol.h"
#include "agent/ToolUtil.h"
#include "core/CommandPlanner.h"
#include "core/PathMapper.h"

namespace toolutil = ::toolutil;

namespace {

ToolResult failResult(const ToolCall& call, const QString& msg,
                      bool blocked) {
  ToolResult r;
  r.tool = call.tool;
  r.summary = agentp::toolSummary(call);
  r.blocked = blocked;
  r.output = msg;
  r.compressed = msg;
  return r;
}

}  // namespace

void AgentTools::runCommandTool(int toolId, const ToolCall& call) {
  QStringList argv;
  const QString program =
      call.args.value(QStringLiteral("program")).toString().trimmed();
  if (!program.isEmpty()) {
    argv << program;
    for (const QJsonValue& v :
         call.args.value(QStringLiteral("args")).toArray()) {
      argv << v.toString();
    }
  } else {
    argv = QProcess::splitCommand(
        call.args.value(QStringLiteral("command")).toString());
  }
  if (argv.isEmpty()) {
    emit finished(
        toolId,
        failResult(call, QStringLiteral("실행할 명령이 비어 있습니다."), false));
    return;
  }
  QString reason;
  if (!guard::checkCommand(argv, &reason, m_autoMode)) {
    ToolResult r =
        failResult(call, QStringLiteral("⛔ 차단됨: ") + reason, true);
    r.detail = guard::describeArgv(argv);
    emit finished(toolId, r);
    return;
  }
  if (m_root.trimmed().isEmpty()) {
    emit finished(
        toolId,
        failResult(call, QStringLiteral("작업 폴더가 설정되지 않았습니다."),
                   false));
    return;
  }
  QString err;
  const QString cwd = guard::resolvePath(
      m_root, call.args.value(QStringLiteral("cwd")).toString(), &err);
  if (cwd.isEmpty()) {
    emit finished(toolId, failResult(call, err, false));
    return;
  }
  int timeoutS = call.args.value(QStringLiteral("timeout_s")).toInt(30);
  timeoutS = qBound(1, timeoutS, 600);
  ToolResult base;
  base.tool = QStringLiteral("run");
  base.summary = agentp::toolSummary(call);
  base.detail = guard::describeArgv(argv);
  startProcess(toolId, base, argv.first(), argv.mid(1), cwd, timeoutS * 1000);
}
void AgentTools::runMakeTool(int toolId, const ToolCall& call) {
  const QJsonObject& a = call.args;
  const QString rawPath =
      a.value(QStringLiteral("path")).toString().trimmed();
  const QString target =
      a.value(QStringLiteral("target")).toString().trimmed();
  QString err;
  const bool winPath = paths::looksWindowsPath(rawPath);
  const bool remoteWin = winPath && !m_sshHost.trimmed().isEmpty();
  QString p = rawPath;
  if (rawPath.isEmpty()) {
    p = m_root;
  }
  if (!rawPath.isEmpty() && !remoteWin) {
    p = guard::resolvePath(m_root, rawPath, &err);
  }
  if (p.isEmpty()) {
    const QString why =
        err.isEmpty() ? QStringLiteral("작업 폴더가 없습니다.") : err;
    emit finished(toolId, failResult(call, why, false));
    return;
  }
  const QString text = target.isEmpty() ? QStringLiteral("make")
                                        : QStringLiteral("make ") + target;
  const CommandPlan plan = cmd::planMake(p, text, m_sshHost, m_pathMap);
  if (!plan.valid) {
    emit finished(
        toolId,
        failResult(call, QStringLiteral("실행할 수 없습니다 · ") + plan.error,
                   false));
    return;
  }
  int timeoutS = call.args.value(QStringLiteral("timeout_s")).toInt(120);
  timeoutS = qBound(1, timeoutS, 600);
  ToolResult base;
  base.tool = QStringLiteral("run_make");
  base.summary = agentp::toolSummary(call);
  base.detail = plan.display;
  startProcess(toolId, base, plan.program, plan.args, plan.workDir,
               timeoutS * 1000);
}