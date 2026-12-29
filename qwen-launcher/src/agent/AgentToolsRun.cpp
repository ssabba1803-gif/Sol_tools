#include "agent/AgentTools.h"

#include "agent/AgentProtocol.h"

void AgentTools::run(int toolId, const ToolCall& call) {
  if (!call.valid) {
    const QString why = call.error.isEmpty()
                            ? QStringLiteral("잘못된 도구 요청")
                            : call.error;
    emitFail(toolId, call, why);
    return;
  }
  if (m_curId >= 0) {
    emitFail(toolId, call, QStringLiteral("이미 다른 명령이 실행 중입니다."));
    return;
  }
  if (call.tool == QLatin1String("read_file")) {
    emit finished(toolId, runRead(call));
    return;
  }
  if (call.tool == QLatin1String("list_dir")) {
    emit finished(toolId, runList(call));
    return;
  }
  if (call.tool == QLatin1String("search")) {
    emit finished(toolId, runSearch(call));
    return;
  }
  if (call.tool == QLatin1String("write_file")) {
    emit finished(toolId, runWrite(toolId, call, false));
    return;
  }
  if (call.tool == QLatin1String("edit_file")) {
    emit finished(toolId, runWrite(toolId, call, true));
    return;
  }
  if (call.tool == QLatin1String("run")) {
    runCommandTool(toolId, call);
    return;
  }
  if (call.tool == QLatin1String("run_make")) {
    runMakeTool(toolId, call);
    return;
  }
  emitFail(toolId, call,
           QStringLiteral("알 수 없는 도구입니다: %1").arg(call.tool));
}
