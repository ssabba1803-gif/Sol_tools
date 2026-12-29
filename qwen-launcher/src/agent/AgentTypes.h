#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

// One tool request parsed from a ```tool fenced JSON block.
struct ToolCall {
  bool valid = false;
  QString tool;
  QJsonObject args;
  QString error;
  QString raw;  // JSON text as the model wrote it
};

// Outcome of a tool execution, shown in a card and fed back to the model.
struct ToolResult {
  bool ok = false;
  bool cancelled = false;
  bool timedOut = false;
  bool blocked = false;
  int exitCode = 0;
  QString tool;
  QString summary;     // one-line title, e.g. "run · python3 gen.py"
  QString detail;      // command line or change preview
  QString output;      // log shown when the card is expanded
  QString compressed;  // token-saving digest sent back to the model
  QStringList changedFiles;
  bool canUndo = false;
};
