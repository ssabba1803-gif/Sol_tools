#pragma once

#include <QString>

#include "agent/AgentTypes.h"

namespace agentp {

ToolCall parseToolCall(const QString& text);
QString stripToolBlock(const QString& text);
QString toolSummary(const ToolCall& call);
QString protocolPrompt(int maxSteps, bool autoMode, bool hasSsh);
QString truncateOneLine(QString s, int maxChars);

// Token-saving digest of long tool output (errors + head/tail kept).
QString compressOutput(const QString& text, int maxChars = 6000);
QString safeLeft(const QString& s, int n);

}  // namespace agentp
