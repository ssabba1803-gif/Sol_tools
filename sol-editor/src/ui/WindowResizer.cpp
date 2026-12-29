#include "WindowResizer.h"

#include <QEvent>
#include <QMainWindow>
#include <QMouseEvent>

namespace {
constexpr int kEdge = 7;
constexpr int kMinW = 820;
constexpr int kMinH = 520;
}  // namespace

WindowResizer::WindowResizer(QMainWindow* win) : QObject(win), m_win(win)
{
    win->setMouseTracking(true);
    win->installEventFilter(this);
}

int WindowResizer::edgesAt(const QPoint& pos) const
{
    int e = 0;
    const int w = m_win->width();
    const int h = m_win->height();
    if (pos.x() <= kEdge) {
        e |= Qt::LeftEdge;
    }
    if (pos.x() >= w - kEdge) {
        e |= Qt::RightEdge;
    }
    if (pos.y() <= kEdge) {
        e |= Qt::TopEdge;
    }
    if (pos.y() >= h - kEdge) {
        e |= Qt::BottomEdge;
    }
    return e;
}

void WindowResizer::updateCursor(int edges)
{
    Qt::CursorShape shape = Qt::ArrowCursor;
    const int fdiag = Qt::LeftEdge | Qt::TopEdge;
    const int bdiag = Qt::RightEdge | Qt::BottomEdge;
    const int fdiag2 = Qt::RightEdge | Qt::TopEdge;
    const int bdiag2 = Qt::LeftEdge | Qt::BottomEdge;
    if (edges == fdiag || edges == bdiag) {
        shape = Qt::SizeFDiagCursor;
    } else if (edges == fdiag2 || edges == bdiag2) {
        shape = Qt::SizeBDiagCursor;
    } else if (edges & (Qt::LeftEdge | Qt::RightEdge)) {
        shape = Qt::SizeHorCursor;
    } else if (edges & (Qt::TopEdge | Qt::BottomEdge)) {
        shape = Qt::SizeVerCursor;
    }
    if (m_win->cursor().shape() != shape) {
        m_win->setCursor(shape);
    }
}

bool WindowResizer::handlePress(QMouseEvent* me)
{
    const int edges = edgesAt(me->position().toPoint());
    const bool start = me->button() == Qt::LeftButton && edges != 0
        && !m_win->isMaximized();
    if (!start) {
        return false;
    }
    m_edges = edges;
    m_startPos = me->globalPosition().toPoint();
    m_startGeom = m_win->geometry();
    return true;
}

bool WindowResizer::handleMove(QMouseEvent* me)
{
    if (m_edges == 0) {
        updateCursor(edgesAt(me->position().toPoint()));
        return false;
    }
    const QPoint delta = me->globalPosition().toPoint() - m_startPos;
    QRect g = m_startGeom;
    if (m_edges & Qt::LeftEdge) {
        g.setLeft(qMin(g.right() - kMinW, g.left() + delta.x()));
    }
    if (m_edges & Qt::RightEdge) {
        g.setRight(qMax(g.left() + kMinW, g.right() + delta.x()));
    }
    if (m_edges & Qt::TopEdge) {
        g.setTop(qMin(g.bottom() - kMinH, g.top() + delta.y()));
    }
    if (m_edges & Qt::BottomEdge) {
        g.setBottom(qMax(g.top() + kMinH, g.bottom() + delta.y()));
    }
    m_win->setGeometry(g);
    return true;
}

bool WindowResizer::eventFilter(QObject* watched, QEvent* event)
{
    if (watched != m_win) {
        return QObject::eventFilter(watched, event);
    }
    const QEvent::Type type = event->type();
    if (type == QEvent::Leave) {
        m_win->setCursor(Qt::ArrowCursor);
        return false;
    }
    if (type == QEvent::MouseButtonPress) {
        return handlePress(static_cast<QMouseEvent*>(event));
    }
    if (type == QEvent::MouseMove) {
        return handleMove(static_cast<QMouseEvent*>(event));
    }
    if (type == QEvent::MouseButtonRelease && m_edges != 0) {
        m_edges = 0;
        return true;
    }
    return QObject::eventFilter(watched, event);
}
