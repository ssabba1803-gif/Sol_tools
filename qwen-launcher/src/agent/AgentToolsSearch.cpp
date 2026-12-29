#include "agent/AgentTools.h"

#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

#include "agent/AgentGuard.h"
#include "agent/AgentProtocol.h"
#include "agent/ToolUtil.h"
#include "core/TextDecode.h"

namespace toolutil = ::toolutil;

ToolResult AgentTools::runSearch(const ToolCall& call) const {
  ToolResult r;
  r.tool = call.tool;
  r.summary = agentp::toolSummary(call);
  QString err;
  const QString query = call.args.value(QStringLiteral("query")).toString();
  if (query.isEmpty()) {
    return toolutil::failWith(
        r, QStringLiteral("검색어(query)가 비어 있습니다."));
  }
  const QString base = guard::resolvePath(
      m_root, call.args.value(QStringLiteral("path")).toString(), &err);
  if (base.isEmpty()) {
    return toolutil::failWith(r, err);
  }
  r.detail = QStringLiteral("%1 · %2")
                 .arg(query, toolutil::relOf(m_root, base));
  QString out;
  int matches = 0;
  const QString canonRoot = QFileInfo(m_root).canonicalFilePath();
  QDirIterator it(base, QDir::Files | QDir::Readable,
                  QDirIterator::Subdirectories);
  while (it.hasNext() && matches < 40) {
    const QString path = it.next();
    const bool skip = path.contains(QLatin1String("/.git/")) ||
                      path.contains(QLatin1String("/build/")) ||
                      path.contains(QLatin1String("/node_modules/")) ||
                      path.contains(QLatin1String("/dist/")) ||
                      path.contains(QLatin1String("/.qwen-backups/"));
    if (skip || it.fileInfo().size() > 1024 * 1024) {
      continue;
    }
    // Reject symlinks (including broken ones) that leave the root.
    const QString canon = it.fileInfo().canonicalFilePath();
    const bool linkBad = canonRoot.isEmpty() || canon.isEmpty() ||
                         !guard::withinRoot(canonRoot, canon);
    if (linkBad) {
      continue;
    }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
      continue;
    }
    const QStringList lines =
        textx::decodeBytes(f.read(512 * 1024)).split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size() && matches < 40; ++i) {
      if (!lines.at(i).contains(query, Qt::CaseInsensitive)) {
        continue;
      }
      out += QStringLiteral("%1:%2: %3\n")
                 .arg(toolutil::relOf(m_root, path))
                 .arg(i + 1)
                 .arg(lines.at(i).left(200));
      ++matches;
    }
  }
  r.ok = true;
  r.output = matches > 0
                 ? out
                 : QStringLiteral("'%1' 검색 결과가 없습니다.").arg(query);
  r.compressed = agentp::compressOutput(r.output, 6000);
  return r;
}
