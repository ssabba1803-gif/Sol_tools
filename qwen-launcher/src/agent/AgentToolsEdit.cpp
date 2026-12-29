#include "agent/AgentTools.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "agent/AgentGuard.h"
#include "agent/AgentProtocol.h"
#include "agent/ToolUtil.h"
#include "core/TextDecode.h"
namespace toolutil = ::toolutil;
namespace {
struct EditOutcome {
  bool ok = false;
  QString newText;
  QString preview;
  QString error;
};
EditOutcome prepareEdit(const QString& root, const ToolCall& call) {
  EditOutcome out;
  QString err;
  const QString path = guard::resolvePath(
      root, call.args.value(QStringLiteral("path")).toString(), &err);
  if (path.isEmpty()) {
    out.error = err;
    return out;
  }
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    out.error = QStringLiteral("파일을 열 수 없습니다: %1")
                    .arg(toolutil::relOf(root, path));
    return out;
  }
  const QString text = textx::decodeBytes(f.readAll());
  const QString oldS = call.args.value(QStringLiteral("old")).toString();
  const QString newS = call.args.value(QStringLiteral("new")).toString();
  if (oldS.isEmpty()) {
    out.error = QStringLiteral("old 텍스트가 비어 있습니다 — 기존 문장을 넣으세요");
    return out;
  }
  const int cnt = int(text.count(oldS));
  if (cnt == 0) {
    out.error = QStringLiteral(
        "old 텍스트를 찾을 수 없습니다 — read_file로 먼저 확인하세요");
    return out;
  }
  if (cnt > 1) {
    out.error = QStringLiteral(
                    "old 텍스트가 %1곳에서 일치합니다 — 더 긴 문맥으로 지정하세요")
                    .arg(cnt);
    return out;
  }
  out.newText = text;
  out.newText.replace(oldS, newS);
  out.preview = QStringLiteral("- %1\n+ %2")
                    .arg(agentp::truncateOneLine(oldS, 180),
                         agentp::truncateOneLine(newS, 180));
  out.ok = true;
  return out;
}
}  // namespace
QString AgentTools::previewEdit(const ToolCall& call) const {
  if (call.tool == QLatin1String("write_file")) {
    const QString content =
        call.args.value(QStringLiteral("content")).toString();
    const int lines = int(content.count(QLatin1Char('\n'))) + 1;
    return QStringLiteral("파일 작성 (%1줄): %2\n%3")
        .arg(lines)
        .arg(call.args.value(QStringLiteral("path")).toString(),
             agentp::safeLeft(content, 400));
  }
  const EditOutcome e = prepareEdit(m_root, call);
  if (!e.ok) {
    return QStringLiteral("미리보기 실패: %1").arg(e.error);
  }
  return QStringLiteral("파일 편집 미리보기:\n") + e.preview;
}
ToolResult AgentTools::runWrite(int toolId, const ToolCall& call, bool edit) {
  ToolResult r;
  r.tool = call.tool;
  r.summary = agentp::toolSummary(call);
  QString err;
  const QString path = guard::resolvePath(
      m_root, call.args.value(QStringLiteral("path")).toString(), &err);
  if (path.isEmpty()) {
    return toolutil::failWith(r, err);
  }
  const QString rel = toolutil::relOf(m_root, path);
  r.detail = rel;
  const EditOutcome e = edit ? prepareEdit(m_root, call) : EditOutcome{};
  if (edit && !e.ok) {
    return toolutil::failWith(r, e.error);
  }
  const QString newText =
      edit ? e.newText
           : call.args.value(QStringLiteral("content")).toString();
  const bool existed = QFileInfo::exists(path);
  const QString bak =
      existed ? toolutil::backupPath(m_root, path, toolId) : QString();
  bool backupOk = true;
  if (existed) {
    backupOk = QFile::copy(path, bak);
  }
  if (!backupOk) {
    return toolutil::failWith(
        r, QStringLiteral("백업 파일을 만들 수 없습니다: %1").arg(bak));
  }
  QSaveFile sf(path);
  if (!sf.open(QIODevice::WriteOnly)) {
    return toolutil::failWith(
        r, QStringLiteral("파일을 쓸 수 없습니다: %1").arg(rel));
  }
  sf.write(newText.toUtf8());
  if (!sf.commit()) {
    return toolutil::failWith(
        r, QStringLiteral("파일 저장에 실패했습니다: %1").arg(rel));
  }
  Change ch;
  ch.path = path;
  ch.rel = rel;
  ch.existed = existed;
  ch.backup = existed ? bak : QString();
  ch.hash = QCryptographicHash::hash(newText.toUtf8(),
                                     QCryptographicHash::Sha256);
  m_changes.insert(toolId, ch);
  const int lines = int(newText.count(QLatin1Char('\n'))) + 1;
  r.ok = true;
  r.canUndo = existed;
  r.changedFiles = {rel};
  if (edit) {
    r.detail = rel + QLatin1Char('\n') + e.preview;
  }
  if (!edit) {
    r.detail = QStringLiteral("%1 (%2줄)\n%3")
                   .arg(rel)
                   .arg(lines)
                   .arg(agentp::safeLeft(newText, 400));
  }
  r.output = QStringLiteral("%1 저장 완료: %2 (%3줄)")
                 .arg(edit ? QStringLiteral("편집") : QStringLiteral("작성"),
                      rel)
                 .arg(lines);
  if (existed) {
    r.output += QStringLiteral(" · 백업 생성(.qwen-backups) — 되돌리기 가능");
  }
  r.compressed = r.output;
  return r;
}