#pragma once

#include <QObject>
#include <QPoint>
#include <QRect>

class QMainWindow;
class QMouseEvent;

// Edge dragging resize for the frameless main window (the 8px margins
// around the rounded frame belong to the window itself).
class WindowResizer : public QObject {
    Q_OBJECT
public:
    explicit WindowResizer(QMainWindow* win);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    int edgesAt(const QPoint& pos) const;
    void updateCursor(int edges);
    bool handlePress(QMouseEvent* me);
    bool handleMove(QMouseEvent* me);

    QMainWindow* m_win = nullptr;
    int m_edges = 0;
    QPoint m_startPos;
    QRect m_startGeom;
};
