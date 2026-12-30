#include "ui/WindowFrameNative.h"

#include "core/WindowFrameGeom.h"
#include "ui/WindowFrameWinUtil.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <dwmapi.h>
#include <windows.h>

namespace winframe_native {
namespace {

constexpr DWORD kDwmwaCornerPreference = 33;  // Windows 11 corner pref
constexpr DWORD kDwmcpDefault = 0;            // DWMWCP_DEFAULT
constexpr DWORD kDwmcpDoNotRound = 1;         // DWMWCP_DONOTROUND

HWND asHwnd(quintptr handle) {
    return reinterpret_cast<HWND>(handle);
}

bool workAreaForRect(const RECT& r, winframe::Rect* work) {
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    HMONITOR hm = MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST);
    if (!hm || !GetMonitorInfoW(hm, &mi)) {
        return false;
    }
    work->x = int(mi.rcWork.left);
    work->y = int(mi.rcWork.top);
    work->w = int(mi.rcWork.right - mi.rcWork.left);
    work->h = int(mi.rcWork.bottom - mi.rcWork.top);
    return true;
}

bool workAreaFor(HWND hwnd, winframe::Rect* work) {
    RECT wr{};
    if (!hwnd || !GetWindowRect(hwnd, &wr)) {
        return false;
    }
    return workAreaForRect(wr, work);
}

}  // namespace

void setCornerPreference(quintptr handle, bool square) {
    HWND hwnd = asHwnd(handle);
    if (!hwnd) {
        return;
    }
    const DWORD pref = square ? kDwmcpDoNotRound : kDwmcpDefault;
    DwmSetWindowAttribute(hwnd, kDwmwaCornerPreference, &pref, sizeof(pref));
}

void fitWorkArea(quintptr handle) {
    HWND hwnd = asHwnd(handle);
    winframe::Rect work;
    if (!hwnd || !workAreaFor(hwnd, &work)) {
        return;
    }
    RECT cur{};
    if (GetWindowRect(hwnd, &cur) && int(cur.left) == work.x
        && int(cur.top) == work.y && int(cur.right - cur.left) == work.w
        && int(cur.bottom - cur.top) == work.h) {
        return;
    }
    SetWindowPos(hwnd, nullptr, work.x, work.y, work.w, work.h,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

}  // namespace winframe_native

void WindowFrameNative::handleWindowPosChanging(void* message,
                                                qintptr* result) {
    Q_UNUSED(result);
    auto* msg = static_cast<MSG*>(message);
    auto* wp = reinterpret_cast<WINDOWPOS*>(msg->lParam);
    if (!wp || m_adjusting) {
        return;
    }
    if (wp->flags & (SWP_NOMOVE | SWP_NOSIZE)) {
        return;
    }
    const LONG_PTR style = GetWindowLongPtrW(msg->hwnd, GWL_STYLE);
    if ((style & WS_MAXIMIZE) == 0) {
        return;
    }
    if (wp->cx <= 0 || wp->cy <= 0) {
        return;
    }
    // Monitor of the proposed rect (Win+Shift+Arrow moves a maximized window
    // to another monitor, even one with a negative origin).
    const RECT target{ wp->x, wp->y, wp->x + wp->cx, wp->y + wp->cy };
    winframe::Rect work;
    if (!winframe_native::workAreaForRect(target, &work)) {
        return;
    }
    // Maximized: Windows would inflate the rect by the invisible thick
    // frame; pin it to the exact work area (0px gap on every edge).
    wp->x = work.x;
    wp->y = work.y;
    wp->cx = work.w;
    wp->cy = work.h;
}

void WindowFrameNative::handleSize(void* message, qintptr* result) {
    Q_UNUSED(result);
    auto* msg = static_cast<MSG*>(message);
    const UINT wParam = UINT(msg->wParam);
    if (wParam != SIZE_MAXIMIZED && wParam != SIZE_RESTORED) {
        return;
    }
    const bool zoomed = (wParam == SIZE_MAXIMIZED)
        || (IsZoomed(msg->hwnd) != FALSE);
    if (zoomed && !m_adjusting) {
        m_adjusting = true;
        winframe_native::fitWorkArea(m_hwnd);
        m_adjusting = false;
    }
    if (zoomed == m_maximized) {
        return;
    }
    m_maximized = zoomed;
    winframe_native::setCornerPreference(m_hwnd, zoomed);
    emit maximizedChanged(zoomed);
}

#else

namespace winframe_native {
void setCornerPreference(quintptr, bool) {}
void fitWorkArea(quintptr) {}
}  // namespace winframe_native

void WindowFrameNative::handleWindowPosChanging(void*, qintptr*) {}

void WindowFrameNative::handleSize(void*, qintptr*) {}

#endif
