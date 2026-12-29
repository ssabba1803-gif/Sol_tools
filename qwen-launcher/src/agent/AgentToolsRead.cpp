#include "agent/AgentTools.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "agent/AgentGuard.h"
#include "agent/AgentProtocol.h"
#include "agent/ToolUtil.h"
#include "core/TextDecode.h"

namespace toolutil = ::toolutil;

ToolResult AgentTools::runRead(const ToolCall& call) const {
  ToolResult r;
  r.tool = call.tool;
  r.summary = agentp::toolSummary(call);
  QString err;
  const QString path = guard::resolvePath(
      m_root, call.args.value(QStringLiteral("path")).toString(), &err);
  if (path.isEmpty()) {
    return toolutil::failWith(r, err);
  }
  r.detail = toolutil::relOf(m_root, path);
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return toolutil::failWith(
        r, QStringLiteral("파일을 열 수 없습니다: %1").arg(path));
  }
  const QString text = textx::decodeBytes(f.read(2 * 1024 * 1024));
  const QStringList lines = text.split(QLatin1Char('\n'));
  const int total = int(lines.size());
  const int start = qBound(
      1, call.args.value(QStringLiteral("start")).toInt(1), qMax(1, total));
  int end = call.args.value(QStringLiteral("end")).toInt(start + 199);
  end = qBound(start, end, qMin(total, start + 399));
  QString out;
  for (int i = start; i <= end && i <= total; ++i) {
    out += QStringLiteral("%1| %2\n").arg(i).arg(lines.at(i - 1));
  }
  r.ok = true;
  r.output = QStringLiteral("파일: %1 (%2줄 중 %3-%4줄)\n")
                 .arg(toolutil::relOf(m_root, path))
                 .arg(total)
                 .arg(start)
                 .arg(end) +
             out;
  r.compressed = agentp::compressOutput(r.output, 6000);
  return r;
}

ToolResult AgentTools::runList(const ToolCall& call) const {
  ToolResult r;
  r.tool = call.tool;
  r.summary = agentp::toolSummary(call);
  QString err;
  const QString arg = call.args.value(QStringLiteral("path")).toString();
  const QString path = guard::resolvePath(m_root, arg, &err);
  if (path.isEmpty()) {
    return toolutil::failWith(r, err);
  }
  QDir dir(path);
  if (!dir.exists()) {
    return toolutil::failWith(
        r, QStringLiteral("폴더가 없습니다: %1").arg(arg));
  }
  r.detail = toolutil::relOf(m_root, path);
  QString out;
  const QFileInfoList list = dir.entryInfoList(
      QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Name);
  for (const QFileInfo& fi : list) {
    if (out.count(QLatin1Char('\n')) >= 200) {
      out += QStringLiteral("... (더 많음)\n");
      break;
    }
    const QString suffix =
        fi.isDir() ? QStringLiteral("/")
                   : QStringLiteral(" (%1 B)").arg(fi.size());
    out += fi.fileName() + suffix + QLatin1Char('\n');
  }
  r.ok = true;
  r.output = out.isEmpty() ? QStringLiteral("(빈 폴더)") : out;
  r.compressed = agentp::compressOutput(r.output, 6000);
  return r;
}
