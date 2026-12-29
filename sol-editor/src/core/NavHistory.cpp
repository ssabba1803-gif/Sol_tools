#include "NavHistory.h"

namespace {
constexpr int kMaxNav = 200;

bool sameLoc(const NavLoc& a, const NavLoc& b)
{
    return a.path == b.path && a.line == b.line && a.col == b.col;
}
}  // namespace

void NavHistory::push(const NavLoc& loc)
{
    if (loc.path.isEmpty()) {
        return;
    }
    if (!m_back.isEmpty() && sameLoc(m_back.last(), loc)) {
        m_forward.clear();
        return;
    }
    m_back.append(loc);
    if (m_back.size() > kMaxNav) {
        m_back.removeFirst();
    }
    m_forward.clear();
}

NavLoc NavHistory::back(const NavLoc& current)
{
    if (m_back.isEmpty()) {
        return current;
    }
    if (m_forward.isEmpty() || !sameLoc(m_forward.last(), current)) {
        m_forward.append(current);
    }
    return m_back.takeLast();
}

NavLoc NavHistory::forward(const NavLoc& current)
{
    if (m_forward.isEmpty()) {
        return current;
    }
    if (m_back.isEmpty() || !sameLoc(m_back.last(), current)) {
        m_back.append(current);
    }
    return m_forward.takeLast();
}

void NavHistory::clear()
{
    m_back.clear();
    m_forward.clear();
}
