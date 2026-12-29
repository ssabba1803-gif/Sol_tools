#pragma once

#include "core/Types.h"

namespace sdim {

// Extreme coordinate guard used against hostile / bogus window rects.
constexpr int kMaxCoord = 1000000;

Rect normalizedRect(qint64 x, qint64 y, qint64 w, qint64 h);
Rect clampToBounds(const Rect& r, const Rect& bounds);
Rect intersectRect(const Rect& a, const Rect& b);
bool rectsOverlap(const Rect& a, const Rect& b);

}  // namespace sdim
