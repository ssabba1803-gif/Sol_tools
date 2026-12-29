#include "WindowDragStrip.h"

#include <QMouseEvent>
#include <QWindow>

WindowDragStrip::WindowDragStrip(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("windowDragStrip"));
    setAttribute(Qt::WA_StyledBackground, true);
    setMouseTracking(true);
}

void WindowDragStrip::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    m_dragging = true;
    m_dragOffset = event->globalPosition().toPoint()
        - window()->frameGeometry().topLeft();
    event->accept();
}

void WindowDragStrip::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_dragging || !(event->buttons() & Qt::LeftButton)) {
        return;
    }
    window()->move(event->globalPosition().toPoint() - m_dragOffset);
    event->accept();
}

void WindowDragStrip::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        emit maximizeToggleRequested();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}
