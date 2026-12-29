#pragma once

#include "core/Types.h"

namespace sdim {

// Minimum target window area (40x40 px) to avoid dimming tiny helpers.
constexpr qint64 kMinTargetArea = 40 * 40;

// Pure, cross-platform tracker logic. The platform layer feeds a z-ordered
// Snapshot; this computes the overlay rectangles for every matching window,
// clipped so that windows above the target are never dimmed.
class WindowTracker {
 public:
  // Recomputes overlays and remembers the previous result for change checks.
  QList<OverlaySpec> compute(const Snapshot& snapshot, const DimConfig& cfg);

  // True when the most recent compute() differed from the one before it.
  bool changed() const { return changed_; }
  const QList<OverlaySpec>& last() const { return last_; }

  // Stateless single evaluation.
  static QList<OverlaySpec> evaluate(const Snapshot& snapshot,
                                     const DimConfig& cfg);

 private:
  QList<OverlaySpec> last_;
  bool changed_ = false;
};

}  // namespace sdim
