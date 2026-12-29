#pragma once

#include <QPoint>
#include <QWidget>

// Thin transparent drag zone at the very top pixel of the frame: moves the
// frameless window even when the tab row is hidden (full-bleed mode).
class WindowDragStrip : public QWidget {
    Q_OBJECT
public:
    explicit WindowDragStrip(QWidget* parent = nullptr);

signals:
    void maximizeToggleRequested();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    QPoint m_dragOffset;
    bool m_dragging = false;
};
