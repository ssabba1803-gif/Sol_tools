#include "MonoIcons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace {
QPen iconPen()
{
    return QPen(QColor(0xC9, 0xC9, 0xD1), 2.0, Qt::SolidLine, Qt::RoundCap,
                Qt::RoundJoin);
}
}  // namespace

QIcon monoFileIcon()
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(iconPen());
    p.setBrush(Qt::NoBrush);
    QPainterPath path;
    path.moveTo(8, 5);
    path.lineTo(18, 5);
    path.lineTo(24, 11);
    path.lineTo(24, 27);
    path.lineTo(8, 27);
    path.closeSubpath();
    p.drawPath(path);
    p.drawLine(18, 5, 18, 11);
    p.drawLine(18, 11, 24, 11);
    return QIcon(pm);
}

QIcon monoFolderIcon()
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(iconPen());
    p.setBrush(Qt::NoBrush);
    QPainterPath path;
    path.moveTo(4, 9);
    path.lineTo(13, 9);
    path.lineTo(16, 12);
    path.lineTo(28, 12);
    path.lineTo(28, 25);
    path.lineTo(4, 25);
    path.closeSubpath();
    p.drawPath(path);
    return QIcon(pm);
}
