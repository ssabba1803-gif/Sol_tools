#include <climits>

#include "Check.h"
#include "core/RectMath.h"
#include "core/ZOrderClipper.h"

using namespace sdim;

namespace {

bool isPairwiseDisjoint(const QList<Rect>& rects) {
  for (int i = 0; i < rects.size(); ++i) {
    for (int j = i + 1; j < rects.size(); ++j) {
      if (rectsOverlap(rects.at(i), rects.at(j))) return false;
    }
  }
  return true;
}

qint64 regionArea(const QList<Rect>& rects) {
  qint64 sum = 0;
  for (const Rect& r : rects) sum += r.area();
  return sum;
}

bool allInside(const QList<Rect>& rects, const Rect& outer) {
  for (const Rect& r : rects) {
    if (intersectRect(r, outer) != r) return false;
    if (r.empty()) return false;
  }
  return true;
}

bool pointCovered(const QList<Rect>& rects, int px, int py) {
  for (const Rect& r : rects) {
    if (px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h) return true;
  }
  return false;
}

bool pointInAny(const QList<Rect>& rects, int px, int py) {
  return pointCovered(rects, px, py);
}

// Samples the target on a coarse grid and compares actual vs expected.
bool coverageMatches(const Rect& target, const QList<Rect>& occluders,
                     const QList<Rect>& actual) {
  const int step = qMax(1, qMin(target.w, target.h) / 20);
  for (int py = target.y; py < target.y + target.h; py += step) {
    for (int px = target.x; px < target.x + target.w; px += step) {
      const bool blocked = pointInAny(occluders, px, py);
      if (pointCovered(actual, px, py) == blocked) return false;
    }
  }
  return true;
}

}  // namespace

int main() {
  CHECK(normalizedRect(10, 20, 100, 50) == (Rect{10, 20, 100, 50}));
  CHECK(normalizedRect(10, 20, -100, -50) == (Rect{-90, -30, 100, 50}));
  CHECK(normalizedRect(0, 0, 0, 10).empty());
  CHECK(normalizedRect(0, 0, 10, 0).empty());
  const qint64 big = 1000000000000000LL;
  CHECK(normalizedRect(big, big, 100, 100).empty());
  CHECK(!normalizedRect(qint64(INT_MIN), 0, qint64(INT_MAX), 100).empty());
  const Rect huge = normalizedRect(-big, -big, 2 * big, 2 * big);
  CHECK(!huge.empty());
  CHECK(huge.x >= -kMaxCoord && huge.right() <= kMaxCoord);
  const Rect clamped = clampToBounds(Rect{-50, -50, 200, 200},
                                     Rect{0, 0, 100, 100});
  CHECK(clamped == (Rect{0, 0, 100, 100}));
  CHECK(clampToBounds(Rect{500, 500, 10, 10}, Rect{0, 0, 100, 100}).empty());
  CHECK(intersectRect(Rect{0, 0, 50, 50}, Rect{50, 0, 50, 50}).empty());
  CHECK(rectsOverlap(Rect{0, 0, 50, 50}, Rect{49, 49, 50, 50}));
  CHECK(!rectsOverlap(Rect{0, 0, 50, 50}, Rect{50, 50, 50, 50}));

  const Rect target{0, 0, 100, 100};
  CHECK(visibleRegion(target, {}) == QList<Rect>{target});
  CHECK(visibleRegion(Rect{}, {}) == QList<Rect>{});
  CHECK(visibleRegion(target, {Rect{0, 0, 100, 100}}).isEmpty());
  CHECK(visibleRegion(target, {Rect{-50, -50, 200, 200}}).isEmpty());
  CHECK(visibleRegion(target, {Rect{200, 200, 50, 50}}) ==
        QList<Rect>{target});

  const QList<Rect> topHalf = subtractRect(target, Rect{0, 0, 100, 50});
  CHECK(topHalf == QList<Rect>{(Rect{0, 50, 100, 50})});

  const QList<Rect> corner = subtractRect(target, Rect{0, 0, 30, 30});
  CHECK(regionArea(corner) == 10000 - 900);
  CHECK(isPairwiseDisjoint(corner));
  CHECK(allInside(corner, target));

  const QList<Rect> hole = subtractRect(target, Rect{20, 20, 30, 30});
  CHECK(regionArea(hole) == 10000 - 900);
  CHECK(isPairwiseDisjoint(hole));
  CHECK(allInside(hole, target));
  CHECK(!pointCovered(hole, 30, 30));
  CHECK(pointCovered(hole, 10, 10));
  CHECK(hole.size() == 4);

  const QList<Rect> pair{Rect{0, 0, 100, 30}, Rect{0, 30, 100, 20}};
  const QList<Rect> merged = visibleRegion(target, pair);
  CHECK(merged == QList<Rect>{(Rect{0, 50, 100, 50})});

  const QList<Rect> multi{Rect{10, 10, 20, 20}, Rect{60, 40, 30, 40},
                          Rect{10, 70, 80, 10}};
  const QList<Rect> actual = visibleRegion(target, multi);
  CHECK(isPairwiseDisjoint(actual));
  CHECK(allInside(actual, target));
  CHECK(regionArea(actual) == 10000 - 400 - 1200 - 800 + 300);
  CHECK(coverageMatches(target, multi, actual));

  const QList<Rect> duplicate{Rect{10, 10, 20, 20}, Rect{10, 10, 20, 20}};
  CHECK(regionArea(visibleRegion(target, duplicate)) == 10000 - 400);

  const Rect offTarget{500, 500, 100, 100};
  const QList<Rect> mixedOcc{Rect{-10, -10, 30, 30}, Rect{90, 90, 40, 40}};
  CHECK(visibleRegion(offTarget, mixedOcc) == QList<Rect>{offTarget});
  return finishTest("sol_dim_rects_tests");
}
