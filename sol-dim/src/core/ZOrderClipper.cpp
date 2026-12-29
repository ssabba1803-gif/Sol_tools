#include "core/ZOrderClipper.h"

#include <QVector>
#include <algorithm>

#include "core/RectMath.h"

namespace sdim {
namespace {

struct Run {
  int x0;
  int x1;
  int yStart;
};

int edgeIndex(const QList<int>& edges, int value) {
  return int(std::lower_bound(edges.begin(), edges.end(), value) -
             edges.begin());
}

int inheritedYStart(const QList<Run>& prev, int x0, int x1, int fallback) {
  for (const Run& p : prev) {
    if (p.x0 == x0 && p.x1 == x1) return p.yStart;
  }
  return fallback;
}

bool runMatches(const Run& a, const Run& b) {
  return a.x0 == b.x0 && a.x1 == b.x1 && a.yStart == b.yStart;
}

}  // namespace

QList<Rect> visibleRegion(const Rect& target, const QList<Rect>& occluders) {
  QList<Rect> out;
  if (target.empty()) return out;
  QList<Rect> occ;
  for (const Rect& o : occluders) {
    if (o.empty() || !rectsOverlap(o, target)) continue;
    occ.append(o);
    if (occ.size() >= kMaxOccluders) break;
  }
  if (occ.isEmpty()) {
    out.append(target);
    return out;
  }
  QList<int> xs;
  QList<int> ys;
  xs << target.x << target.x + target.w;
  ys << target.y << target.y + target.h;
  const qint64 tx1 = target.x;
  const qint64 tx2 = qint64(target.x) + target.w;
  const qint64 ty1 = target.y;
  const qint64 ty2 = qint64(target.y) + target.h;
  for (const Rect& o : occ) {
    xs << int(qMax(qint64(o.x), tx1)) << int(qMin(qint64(o.right()), tx2));
    ys << int(qMax(qint64(o.y), ty1)) << int(qMin(qint64(o.bottom()), ty2));
  }
  std::sort(xs.begin(), xs.end());
  xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
  std::sort(ys.begin(), ys.end());
  ys.erase(std::unique(ys.begin(), ys.end()), ys.end());
  const int nx = xs.size() - 1;
  const int ny = ys.size() - 1;
  if (nx <= 0 || ny <= 0) {
    out.append(target);
    return out;
  }
  QVector<quint8> covered(nx * ny, 0);
  for (const Rect& o : occ) {
    const int i0 = qBound(0, edgeIndex(xs, o.x), nx);
    const int i1 = qBound(0, edgeIndex(xs, o.right()), nx);
    const int j0 = qBound(0, edgeIndex(ys, o.y), ny);
    const int j1 = qBound(0, edgeIndex(ys, o.bottom()), ny);
    for (int j = j0; j < j1; ++j) {
      for (int i = i0; i < i1; ++i) covered[j * nx + i] = 1;
    }
  }
  QList<Run> prev;
  for (int j = 0; j < ny; ++j) {
    QList<Run> cur;
    int i = 0;
    while (i < nx) {
      if (covered.at(j * nx + i)) {
        ++i;
        continue;
      }
      const int start = i;
      while (i < nx && !covered.at(j * nx + i)) ++i;
      const int yStart = inheritedYStart(prev, start, i, j);
      cur.append(Run{start, i, yStart});
    }
    for (const Run& p : prev) {
      bool kept = false;
      for (const Run& c : cur) {
        if (runMatches(p, c)) {
          kept = true;
          break;
        }
      }
      if (kept) continue;
      out.append(Rect{xs.at(p.x0), ys.at(p.yStart),
                      xs.at(p.x1) - xs.at(p.x0),
                      ys.at(j) - ys.at(p.yStart)});
    }
    prev = cur;
  }
  for (const Run& p : prev) {
    out.append(Rect{xs.at(p.x0), ys.at(p.yStart),
                    xs.at(p.x1) - xs.at(p.x0),
                    ys.at(ny) - ys.at(p.yStart)});
  }
  return out;
}

QList<Rect> subtractRect(const Rect& base, const Rect& hole) {
  QList<Rect> occ;
  occ.append(hole);
  return visibleRegion(base, occ);
}

}  // namespace sdim
