#pragma once

#include <QTabBar>

// Dark tab bar with a hand-painted close cross per tab, hosted in TitleBar.
class TabBar : public QTabBar {
    Q_OBJECT
public:
    explicit TabBar(QWidget* parent = nullptr);
    QSize tabSizeHint(int index) const override;

signals:
    void closeClicked(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QRect closeRect(int index) const;
};
