#pragma once

#include <QPoint>
#include <QWidget>

class QLabel;
class TabBar;

// Full-bleed top row: tabs start at the window's top pixel (no separate
// title bar strip). The right side leaves room for the floating capsule.
class TitleBar : public QWidget {
    Q_OBJECT
public:
    explicit TitleBar(QWidget* parent = nullptr);

    void addTabBar(TabBar* bar);
    void setPath(const QString& path, bool dirty);
    QString pathLabelText() const;

signals:
    void maximizeRequested();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void updateElidedPath();

    QLabel* m_pathLabel = nullptr;
    QString m_fullPath;
    bool m_dirty = false;
    QPoint m_dragOffset;
    bool m_dragging = false;
};
