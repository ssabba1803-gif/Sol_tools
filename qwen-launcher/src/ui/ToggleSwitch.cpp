#include "ui/ToggleSwitch.h"

#include <QPainter>

ToggleSwitch::ToggleSwitch(QWidget* parent) : QAbstractButton(parent) {
  setCheckable(true);
  setCursor(Qt::PointingHandCursor);
  setFixedSize(46, 26);
  connect(this, &QAbstractButton::toggled, this,
          [this]() { update(); });
}

void ToggleSwitch::paintEvent(QPaintEvent*) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  const QRectF r(1, 2, width() - 2, height() - 4);
  const QColor track = isChecked() ? QColor(QStringLiteral("#8B5CF6"))
                                   : QColor(QStringLiteral("#3A3A46"));
  p.setPen(Qt::NoPen);
  p.setBrush(track);
  p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
  const qreal d = r.height() - 4;
  const qreal x = isChecked() ? r.right() - d - 2 : r.left() + 2;
  p.setBrush(Qt::white);
  p.drawEllipse(QRectF(x, r.top() + 2, d, d));
}
