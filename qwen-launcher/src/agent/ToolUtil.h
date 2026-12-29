#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QString>

#include "agent/AgentTypes.h"

namespace toolutil {

inline ToolResult failWith(ToolResult r, const QString& msg) {
  r.ok = false;
  r.output = msg;
  r.compressed = msg;
  return r;
}

inline QString relOf(const QString& root, const QString& path) {
  const QString rel = QDir(root).relativeFilePath(path);
  return rel.isEmpty() ? path : rel;
}

// Unique backup inside <root>/.qwen-backups — never touches a user's .bak.
inline QString backupPath(const QString& root, const QString& path,
                          int toolId) {
  const QString dir = QDir(root).filePath(QStringLiteral(".qwen-backups"));
  QDir().mkpath(dir);
  const QString base = QString::number(toolId) + QLatin1Char('-') +
                       QFileInfo(path).fileName();
  QString cand = QDir(dir).filePath(base + QStringLiteral(".bak"));
  int n = 1;
  while (QFile::exists(cand)) {
    cand = QDir(dir).filePath(base + QLatin1Char('-') +
                              QString::number(n++) + QStringLiteral(".bak"));
  }
  return cand;
}

}  // namespace toolutil
