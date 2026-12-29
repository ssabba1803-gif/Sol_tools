#pragma once

#include <random>

#include "core/RectMath.h"
#include "core/Types.h"

namespace redteam {

inline bool disjointAll(const QList<sdim::Rect>& rects) {
  for (int i = 0; i < rects.size(); ++i) {
    for (int j = i + 1; j < rects.size(); ++j) {
      if (sdim::rectsOverlap(rects.at(i), rects.at(j))) return false;
    }
  }
  return true;
}

inline bool insideAll(const QList<sdim::Rect>& rects, const sdim::Rect& outer) {
  for (const sdim::Rect& r : rects) {
    if (r.empty() || sdim::intersectRect(r, outer) != r) return false;
  }
  return true;
}

inline qint64 sumArea(const QList<sdim::Rect>& rects) {
  qint64 s = 0;
  for (const sdim::Rect& r : rects) s += r.area();
  return s;
}

inline bool hit(const QList<sdim::Rect>& rects, int x, int y) {
  for (const sdim::Rect& r : rects) {
    if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return true;
  }
  return false;
}

inline sdim::Rect randomRect(std::mt19937& rng, int lo, int hi, int maxSize) {
  std::uniform_int_distribution<int> pos(lo, hi);
  std::uniform_int_distribution<int> size(1, maxSize);
  return sdim::Rect{pos(rng), pos(rng), size(rng), size(rng)};
}

inline sdim::WindowInfo randomWindow(quintptr id, const sdim::Rect& r) {
  sdim::WindowInfo w;
  w.id = id;
  w.title = QStringLiteral("창 %1").arg(id);
  w.process = QStringLiteral("proc%1.exe").arg(id % 7);
  w.rect = r;
  w.visible = true;
  w.iconic = (id % 23) == 0;
  w.tool = (id % 31) == 0;
  return w;
}

}  // namespace redteam
