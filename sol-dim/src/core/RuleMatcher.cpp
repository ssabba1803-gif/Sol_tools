#include "core/RuleMatcher.h"

namespace sdim {

namespace {

void appendSanitized(QString& out, QChar c) {
  if (!c.isSpace()) {
    out.append(c);
    return;
  }
  if (!out.isEmpty() && !out.endsWith(' ')) out.append(' ');
}

}  // namespace

QString sanitizePattern(const QString& text) {
  QString out;
  out.reserve(qMin(text.size(), kMaxPattern));
  for (const QChar c : text) {
    const ushort u = c.unicode();
    if (u == 0x7F) continue;
    if (u < 0x20 && !c.isSpace()) continue;
    appendSanitized(out, c);
    if (out.size() >= kMaxPattern) break;
  }
  while (out.endsWith(' ')) out.chop(1);
  return out;
}

bool ruleValid(const Rule& rule) {
  if (rule.pattern.isEmpty() || rule.pattern.size() > kMaxPattern) return false;
  return rule.pattern == sanitizePattern(rule.pattern);
}

Rule parseRule(const QString& raw) {
  const QString trimmed = raw.trimmed();
  if (trimmed.startsWith(QStringLiteral("title:"), Qt::CaseInsensitive)) {
    return Rule{sanitizePattern(trimmed.mid(6)), MatchField::Title};
  }
  if (trimmed.startsWith(QStringLiteral("process:"), Qt::CaseInsensitive)) {
    return Rule{sanitizePattern(trimmed.mid(8)), MatchField::Process};
  }
  return Rule{sanitizePattern(trimmed), MatchField::Any};
}

QString serializeRule(const Rule& rule) {
  if (rule.field == MatchField::Title) {
    return QStringLiteral("title:") + rule.pattern;
  }
  if (rule.field == MatchField::Process) {
    return QStringLiteral("process:") + rule.pattern;
  }
  return rule.pattern;
}

bool matchesRule(const WindowInfo& window, const Rule& rule) {
  if (!ruleValid(rule)) return false;
  const Qt::CaseSensitivity cs = Qt::CaseInsensitive;
  if (rule.field == MatchField::Title) {
    return window.title.contains(rule.pattern, cs);
  }
  if (rule.field == MatchField::Process) {
    return window.process.contains(rule.pattern, cs);
  }
  return window.title.contains(rule.pattern, cs) ||
         window.process.contains(rule.pattern, cs);
}

bool matchesAny(const WindowInfo& window, const QList<Rule>& rules) {
  for (const Rule& r : rules) {
    if (matchesRule(window, r)) return true;
  }
  return false;
}

bool containsRule(const QList<Rule>& rules, const Rule& rule) {
  for (const Rule& r : rules) {
    if (r == rule) return true;
  }
  return false;
}

QList<Rule> validRules(const QList<Rule>& rules) {
  QList<Rule> out;
  for (const Rule& r : rules) {
    if (!ruleValid(r) || containsRule(out, r)) continue;
    out.append(r);
  }
  return out;
}

}  // namespace sdim
