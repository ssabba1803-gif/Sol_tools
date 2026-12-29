#include "ui/IconLoader.h"

#include <QPainter>
#include <QPixmap>

static void ensureSolMailResources() {
  Q_INIT_RESOURCE(sol_mail);
}

namespace iconloader {

const QIcon& appIcon() {
  static QIcon icon = []() {
    ensureSolMailResources();
    QIcon i(QStringLiteral(":/icons/sol_mail_256.png"));
    if (i.isNull()) {
      i = QIcon(QStringLiteral(":/icons/sol_mail.ico"));
    }
    return i;
  }();
  return icon;
}

QIcon badgeIcon(int size) {
  QIcon icon = appIcon();
  QPixmap base = icon.pixmap(size, size);
  if (base.isNull()) {
    return icon;
  }
  QPixmap out = base.copy();
  QPainter p(&out);
  p.setRenderHint(QPainter::Antialiasing, true);
  const qreal d = size * 0.42;
  const QRectF r(size - d - 1, size - d - 1, d, d);
  p.setPen(QPen(QColor(QStringLiteral("#18181B")), 2));
  p.setBrush(QColor(QStringLiteral("#EF4444")));
  p.drawEllipse(r);
  p.end();
  return QIcon(out);
}

}  // namespace iconloader
