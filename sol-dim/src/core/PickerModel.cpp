#include "core/PickerModel.h"

#include "core/RectMath.h"
#include "core/RuleMatcher.h"
#include "core/WindowTracker.h"

namespace sdim {

QList<WindowCandidate> buildCandidates(const Snapshot& snapshot,
                                       const DimConfig& cfg) {
  QList<WindowCandidate> out;
  const QList<Rule> rules = validRules(cfg.rules);
  const Rect bounds = normalizedRect(snapshot.bounds.x, snapshot.bounds.y,
                                     snapshot.bounds.w, snapshot.bounds.h);
  for (const WindowInfo& w : snapshot.windows) {
    if (!w.visible || w.iconic || w.tool || w.id == 0) continue;
    Rect r = normalizedRect(w.rect.x, w.rect.y, w.rect.w, w.rect.h);
    if (!bounds.empty()) r = clampToBounds(r, bounds);
    if (r.empty() || r.area() < kMinTargetArea) continue;
    const QString title = w.title.simplified();
    if (title.isEmpty() && w.process.isEmpty()) continue;
    WindowCandidate c;
    c.title = title.isEmpty() ? QStringLiteral("(제목 없음)") : title;
    if (c.title.size() > 90) c.title = c.title.left(88) + QStringLiteral("…");
    c.process = w.process;
    c.targeted = matchesAny(w, rules);
    out.append(c);
    if (out.size() >= kMaxCandidates) break;
  }
  return out;
}

Rule candidateRule(const WindowCandidate& candidate) {
  if (!candidate.process.trimmed().isEmpty()) {
    return Rule{sanitizePattern(candidate.process), MatchField::Process};
  }
  return Rule{sanitizePattern(candidate.title), MatchField::Title};
}

bool candidateMatchesRule(const WindowCandidate& candidate, const Rule& rule) {
  if (!ruleValid(rule)) return false;
  WindowInfo w;
  w.title = candidate.title;
  w.process = candidate.process;
  return matchesRule(w, rule);
}

}  // namespace sdim
