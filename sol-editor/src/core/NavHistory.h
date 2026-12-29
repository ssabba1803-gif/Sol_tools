#pragma once

#include <QString>
#include <QVector>

// Navigation location (definition jump / search jump) for Alt+Left/Right.
struct NavLoc {
    QString path;
    int line = 0;  // 0-based
    int col = 0;
    int len = 0;
};

class NavHistory {
public:
    void push(const NavLoc& loc);
    bool canBack() const { return !m_back.isEmpty(); }
    bool canForward() const { return !m_forward.isEmpty(); }
    NavLoc back(const NavLoc& current);
    NavLoc forward(const NavLoc& current);
    void clear();
    int backCount() const { return m_back.size(); }
    int forwardCount() const { return m_forward.size(); }

private:
    QVector<NavLoc> m_back;
    QVector<NavLoc> m_forward;
};
