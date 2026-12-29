#include "core/RectMath.h"

namespace sdim {
namespace {

qint64 clampCoord(qint64 v) {
  if (v < -kMaxCoord) return -kMaxCoord;
  if (v > kMaxCoord) return kMaxCoord;
  return v;
}

int toIntClamped(qint64 v) {
  if (v < -kMaxCoord) return -kMaxCoord;
  if (v > kMaxCoord) return kMaxCoord;
  return static_cast<int>(v);
}

}  // namespace

Rect normalizedRect(qint64 x, qint64 y, qint64 w, qint64 h) {
  if (w < 0) {
    x += w;
    w = -w;
  }
  if (h < 0) {
    y += h;
    h = -h;
  }
  if (w == 0 || h == 0) return Rect{};
  x = clampCoord(x);
  y = clampCoord(y);
  if (w > 2 * qint64(kMaxCoord)) w = 2 * qint64(kMaxCoord);
  if (h > 2 * qint64(kMaxCoord)) h = 2 * qint64(kMaxCoord);
  const qint64 x2 = clampCoord(x + w);
  const qint64 y2 = clampCoord(y + h);
  if (x2 <= x || y2 <= y) return Rect{};
  Rect r;
  r.x = toIntClamped(x);
  r.y = toIntClamped(y);
  r.w = toIntClamped(x2 - x);
  r.h = toIntClamped(y2 - y);
  return r;
}

Rect intersectRect(const Rect& a, const Rect& b) {
  if (a.empty() || b.empty()) return Rect{};
  const qint64 x1 = qMax(qint64(a.x), qint64(b.x));
  const qint64 y1 = qMax(qint64(a.y), qint64(b.y));
  const qint64 x2 = qMin(qint64(a.right()), qint64(b.right()));
  const qint64 y2 = qMin(qint64(a.bottom()), qint64(b.bottom()));
  if (x2 <= x1 || y2 <= y1) return Rect{};
  Rect r;
  r.x = toIntClamped(x1);
  r.y = toIntClamped(y1);
  r.w = toIntClamped(x2 - x1);
  r.h = toIntClamped(y2 - y1);
  return r;
}

Rect clampToBounds(const Rect& r, const Rect& bounds) {
  if (r.empty()) return Rect{};
  if (bounds.empty()) return r;
  return intersectRect(r, bounds);
}

bool rectsOverlap(const Rect& a, const Rect& b) {
  if (a.empty() || b.empty()) return false;
  const qint64 x1 = qMax(qint64(a.x), qint64(b.x));
  const qint64 y1 = qMax(qint64(a.y), qint64(b.y));
  const qint64 x2 = qMin(qint64(a.right()), qint64(b.right()));
  const qint64 y2 = qMin(qint64(a.bottom()), qint64(b.bottom()));
  return x2 > x1 && y2 > y1;
}

}  // namespace sdim
