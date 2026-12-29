#include "TabBar.h"

#include <QMouseEvent>
#include <QPainter>

TabBar::TabBar(QWidget* parent) : QTabBar(parent)
{
    setMovable(true);
    setExpanding(false);
    setElideMode(Qt::ElideRight);
    setDrawBase(false);
    setFocusPolicy(Qt::NoFocus);
    setUsesScrollButtons(true);
}

QSize TabBar::tabSizeHint(int index) const
{
    QSize s = QTabBar::tabSizeHint(index);
    s.setWidth(qBound(110, s.width() + 28, 240));
    s.setHeight(30);
    return s;
}

QRect TabBar::closeRect(int index) const
{
    const QRect r = tabRect(index);
    return QRect(r.right() - 20, r.top() + (r.height() - 12) / 2, 12, 12);
}

void TabBar::paintEvent(QPaintEvent* event)
{
    QTabBar::paintEvent(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    for (int i = 0; i < count(); ++i) {
        const QRect r = closeRect(i);
        const bool selected = i == currentIndex();
        p.setPen(QPen(selected ? QColor(0xD0, 0xD0, 0xDA)
                               : QColor(0x7A, 0x7A, 0x86),
                      1.4, Qt::SolidLine, Qt::RoundCap));
        const QPointF c = r.center();
        p.drawLine(QPointF(c.x() - 3.5, c.y() - 3.5),
                   QPointF(c.x() + 3.5, c.y() + 3.5));
        p.drawLine(QPointF(c.x() + 3.5, c.y() - 3.5),
                   QPointF(c.x() - 3.5, c.y() + 3.5));
    }
}

void TabBar::mouseReleaseEvent(QMouseEvent* event)
{
    const QPoint pos = event->position().toPoint();
    int hit = -1;
    for (int i = 0; i < count(); ++i) {
        if (closeRect(i).adjusted(-3, -3, 3, 3).contains(pos)) {
            hit = i;
            break;
        }
    }
    const bool isLeft = event->button() == Qt::LeftButton;
    const bool isMiddle = event->button() == Qt::MiddleButton;
    if (isLeft && hit >= 0) {
        emit closeClicked(hit);
        event->accept();
        return;
    }
    const int idx = tabAt(pos);
    if (isMiddle && idx >= 0) {
        emit closeClicked(idx);
        event->accept();
        return;
    }
    QTabBar::mouseReleaseEvent(event);
}
