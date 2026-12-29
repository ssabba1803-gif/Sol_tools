#include "ui/IconFactory.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

namespace iconfactory {

QPixmap logoPixmap(int size) {
  const int s = qMax(8, size);
  QPixmap pm(s, s);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);
  const qreal d = qreal(s);
  QLinearGradient g(0, 0, d, d);
  g.setColorAt(0.0, QColor(QStringLiteral("#8B5CF6")));
  g.setColorAt(1.0, QColor(QStringLiteral("#4C1D95")));
  p.setPen(Qt::NoPen);
  p.setBrush(g);
  p.drawEllipse(QRectF(d * 0.04, d * 0.04, d * 0.92, d * 0.92));
  QPainterPath moon;
  moon.addEllipse(QRectF(d * 0.24, d * 0.20, d * 0.50, d * 0.60));
  QPainterPath cut;
  cut.addEllipse(QRectF(d * 0.38, d * 0.12, d * 0.48, d * 0.58));
  p.setBrush(QColor(QStringLiteral("#F5F2FF")));
  p.drawPath(moon.subtracted(cut));
  p.setBrush(QColor(QStringLiteral("#DDD6FE")));
  p.drawEllipse(QPointF(d * 0.72, d * 0.30), d * 0.035, d * 0.035);
  return pm;
}

QPixmap swatchPixmap(const QColor& color, int size) {
  QPixmap pm(size, size);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(QPen(QColor(QStringLiteral("#4A4A60")), 1));
  p.setBrush(color);
  p.drawEllipse(QRectF(1, 1, size - 2, size - 2));
  return pm;
}

QIcon appIcon() {
  QIcon icon;
  for (int s : {16, 24, 32, 48, 64, 128}) icon.addPixmap(logoPixmap(s));
  return icon;
}

}  // namespace iconfactory
