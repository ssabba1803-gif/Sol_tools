#pragma once

#include <QRect>

class QPainter;

// v1.5 one-click follow-up flag ("고정"): a small star at the right end of a
// mail row. The same rect is used for painting and for the click hit test.
namespace mailflag {

QRect hitRect(const QRect& box);
void paint(QPainter* p, const QRect& box, bool flagged, bool hover);

}  // namespace mailflag
