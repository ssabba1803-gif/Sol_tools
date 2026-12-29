#pragma once

#include "core/Types.h"

namespace sdim {

// Above this many occluders only the top-most ones are considered, which
// keeps the grid bounded even for hostile snapshots.
constexpr int kMaxOccluders = 64;

// Returns the part of |target| not covered by any |occluders| rectangle,
// as a deterministic list of non-overlapping, merged rectangles in screen
// coordinates. Occluders are given top-most first.
QList<Rect> visibleRegion(const Rect& target, const QList<Rect>& occluders);

// Convenience wrapper for a single occluder.
QList<Rect> subtractRect(const Rect& base, const Rect& hole);

}  // namespace sdim
