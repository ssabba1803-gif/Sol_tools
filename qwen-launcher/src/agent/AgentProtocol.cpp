#include "agent/AgentProtocol.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace agentp {

namespace {

QRegularExpression fenceRe() {
  return QRegularExpression(QStringLiteral(R"(```tool[ \t]*\r?\n(.*?)```)"),
                            QRegularExpression::DotMatchesEverythingOption);
}

QString runText(const QJsonObject& a) {
  const QString cmd = a.value(QStringLiteral("command")).toString();
  return cmd.isEmpty() ? a.value(QStringLiteral("program")).toString()
                       : cmd;
}

}  // namespace

QString truncateOneLine(QString s, int maxChars) {
  s.replace(QLatin1Char('\n'), QLatin1Char(' '));
  s.replace(QLatin1Char('\r'), QLatin1Char(' '));
  s = s.simplified();
  if (s.size() > maxChars) {
    s = s.left(maxChars) + QStringLiteral("…");
  }
  return s;
}

ToolCall parseToolCall(const QString& text) {
  ToolCall call;
  const QRegularExpressionMatch m = fenceRe().match(text);
  if (!m.hasMatch()) {
    return call;
  }
  call.raw = m.captured(1).trimmed();
  const QJsonDocument doc = QJsonDocument::fromJson(call.raw.toUtf8());
  if (!doc.isObject()) {
    call.error = QStringLiteral("도구 요청 JSON을 해석할 수 없습니다");
    return call;
  }
  const QJsonObject obj = doc.object();
  call.tool = obj.value(QStringLiteral("tool")).toString().trimmed();
  if (call.tool.isEmpty()) {
    call.error = QStringLiteral("도구 이름이 없습니다");
    return call;
  }
  if (obj.value(QStringLiteral("args")).isObject()) {
    call.args = obj.value(QStringLiteral("args")).toObject();
  } else if (obj.value(QStringLiteral("arguments")).isObject()) {
    call.args = obj.value(QStringLiteral("arguments")).toObject();
  } else {
    call.args = obj;
  }
  call.valid = true;
  return call;
}

QString stripToolBlock(const QString& text) {
  const QRegularExpressionMatch m = fenceRe().match(text);
  if (!m.hasMatch()) {
    return text.trimmed();
  }
  QString out = text;
  out.remove(int(m.capturedStart()), int(m.capturedLength()));
  return out.trimmed();
}

QString toolSummary(const ToolCall& call) {
  const QJsonObject& a = call.args;
  const QString path = a.value(QStringLiteral("path")).toString();
  if (call.tool == QLatin1String("read_file")) {
    return QStringLiteral("파일 읽기 · %1").arg(path);
  }
  if (call.tool == QLatin1String("list_dir")) {
    return QStringLiteral("폴더 목록 · %1")
        .arg(path.isEmpty() ? QStringLiteral("작업 폴더") : path);
  }
  if (call.tool == QLatin1String("search")) {
    return QStringLiteral("검색 · %1")
        .arg(a.value(QStringLiteral("query")).toString());
  }
  if (call.tool == QLatin1String("write_file")) {
    return QStringLiteral("파일 작성 · %1").arg(path);
  }
  if (call.tool == QLatin1String("edit_file")) {
    return QStringLiteral("파일 편집 · %1").arg(path);
  }
  if (call.tool == QLatin1String("run_make")) {
    const QString target = a.value(QStringLiteral("target")).toString();
    return QStringLiteral("make 실행 · %1")
        .arg(target.isEmpty() ? QStringLiteral("기본 타깃") : target);
  }
  if (call.tool == QLatin1String("run")) {
    const QString cmd = runText(a);
    return QStringLiteral("실행 · %1").arg(truncateOneLine(cmd, 70));
  }
  return QStringLiteral("도구 · %1").arg(call.tool);
}

QString protocolPrompt(int maxSteps, bool autoMode, bool hasSsh) {
  const QString mode = autoMode
                           ? QStringLiteral("AUTO (tools run immediately)")
                           : QStringLiteral("CONFIRM (user presses Run first)");
  const QString ssh = hasSsh
                          ? QStringLiteral(
                                "SSH make: run_make re-runs make on the mapped "
                                "Linux host when sshHost/pathMap are set.")
                          : QStringLiteral(
                                "No SSH host is configured; run_make runs make "
                                "locally in the work folder.");
  return QStringLiteral(
             "\n\n[Tool protocol — Qwen Launcher v1.1]\n"
             "Work folder tools. Mode: %1. Step cap: %2.\n"
             "To call ONE tool, reply with only a fenced block:\n"
             "```tool\n"
             "{\"tool\":\"read_file\",\"path\":\"src/main.cpp\",\"start\":1,"
             "\"end\":120}\n"
             "```\n"
             "Tools: read_file{path,start,end} | list_dir{path?} | "
             "search{query,path?} | write_file{path,content} | "
             "edit_file{path,old,new} | run{command} or "
             "run{program,args,timeout_s} | run_make{path?,target?}.\n"
             "%3\n"
             "After a tool result you get another turn. When done (or no "
             "tool is needed), answer normally in the user's language "
             "without a ```tool block.\n"
             "Safety rules (always): stay inside the work folder (no .., "
             "no outside absolute paths); destructive commands (rm -rf, "
             "format, shutdown, taskkill on powerpnt/excel/winword) are "
             "blocked; edit PPT/Excel only as pure files with python-pptx "
             "/ openpyxl and save to a NEW name like name_v2.pptx; never "
             "kill open Office apps; prefer edit_file with small old/new "
             "text over rewriting a whole file.\n")
      .arg(mode)
      .arg(maxSteps)
      .arg(ssh);
}

}  // namespace agentp
