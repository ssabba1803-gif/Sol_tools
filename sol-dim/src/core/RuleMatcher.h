#pragma once

#include "core/Types.h"

namespace sdim {

constexpr int kMaxPattern = 120;

// Trims, drops control characters, collapses whitespace, caps length.
QString sanitizePattern(const QString& text);
bool ruleValid(const Rule& rule);

// Accepts optional "title:" / "process:" prefixes, otherwise matches both.
Rule parseRule(const QString& raw);
QString serializeRule(const Rule& rule);

bool matchesRule(const WindowInfo& window, const Rule& rule);
bool matchesAny(const WindowInfo& window, const QList<Rule>& rules);
bool containsRule(const QList<Rule>& rules, const Rule& rule);
QList<Rule> validRules(const QList<Rule>& rules);

}  // namespace sdim
