#pragma once

#include <QString>
#include <QStringList>

// Splits free text into safe tokens (strips FTS operators and quotes).
QStringList searchTokens(const QString& text);
// Builds a quoted prefix-AND FTS5 MATCH expression; empty when no tokens.
QString buildFtsMatch(const QString& text);
