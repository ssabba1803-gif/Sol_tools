#include "core/WindowTracker.h"

#include "core/DimColor.h"
#include "core/RectMath.h"
#include "core/RuleMatcher.h"
#include "core/ZOrderClipper.h"

namespace sdim {
namespace {

bool basicWindowOk(const WindowInfo& w) {
  if (w.id == 0) return false;
  if (!w.visible || w.iconic || w.tool || w.own) return false;
  return w.rect.w > 0 && w.rect.h > 0;
}

// Tool windows, menus, the taskbar and our own popup are not targets, but
// they still sit above targets and must clip the visible overlay region.
bool occluderOk(const WindowInfo& w) {
  if (w.id == 0) return false;
  if (!w.visible || w.iconic) return false;
  return w.rect.w > 0 && w.rect.h > 0;
}

Rect windowRect(const WindowInfo& w, const Rect& bounds) {
  Rect r = normalizedRect(w.rect.x, w.rect.y, w.rect.w, w.rect.h);
  if (!bounds.empty()) r = clampToBounds(r, bounds);
  return r;
}

bool buildSpec(const WindowInfo& w, const Rect& r,
               const QList<Rect>& above, const Rgba& color,
               OverlaySpec* out) {
  const QList<Rect> visible = visibleRegion(r, above);
  if (visible.isEmpty()) return false;
  out->windowId = w.id;
  out->rect = r;
  out->visible = visible;
  out->color = color;
  return true;
}

}  // namespace

QList<OverlaySpec> WindowTracker::evaluate(const Snapshot& snapshot,
                                           const DimConfig& cfg) {
  QList<OverlaySpec> out;
  if (!cfg.enabled) return out;
  const QList<Rule> rules = validRules(cfg.rules);
  if (rules.isEmpty()) return out;
  const Rect bounds = normalizedRect(snapshot.bounds.x, snapshot.bounds.y,
                                     snapshot.bounds.w, snapshot.bounds.h);
  const Rgba color = overlayColor(cfg.darkness, cfg.preset);
  QList<Rect> above;
  for (const WindowInfo& w : snapshot.windows) {
    const Rect r = windowRect(w, bounds);
    const bool occ = occluderOk(w) && !r.empty();
    const bool target = occ && basicWindowOk(w) &&
                        r.area() >= kMinTargetArea && matchesAny(w, rules);
    OverlaySpec spec;
    if (target && buildSpec(w, r, above, color, &spec)) out.append(spec);
    if (occ) above.append(r);
  }
  return out;
}

QList<OverlaySpec> WindowTracker::compute(const Snapshot& snapshot,
                                          const DimConfig& cfg) {
  const QList<OverlaySpec> next = evaluate(snapshot, cfg);
  changed_ = next != last_;
  last_ = next;
  return last_;
}

}  // namespace sdim
