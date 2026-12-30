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

constexpr LONG_PTR kFrameStyles =
    WS_THICKFRAME | WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_CAPTION | WS_SYSMENU;
constexpr DWORD kDwmwaBorderColor = 34;  // Windows 11 border color
constexpr DWORD kDwmwaColorNone = 0xFFFFFFFE;

winframe::Rect rectFromNative(const RECT& r) {
    return winframe::Rect{ int(r.left), int(r.top), int(r.right - r.left),
                           int(r.bottom - r.top) };
}

RECT rectToNative(const winframe::Rect& r) {
    RECT out{};
    out.left = r.x;
    out.top = r.y;
    out.right = r.x + r.w;
    out.bottom = r.y + r.h;
    return out;
}

bool monitorWork(HWND hwnd, winframe::Rect* mon, winframe::Rect* work) {
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    HMONITOR hm = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    if (!hm || !GetMonitorInfoW(hm, &mi)) {
        return false;
    }
    *mon = rectFromNative(mi.rcMonitor);
    *work = rectFromNative(mi.rcWork);
    return true;
}

}  // namespace

void applyFrame(quintptr handle) {
    HWND hwnd = reinterpret_cast<HWND>(handle);
    if (!hwnd) {
        return;
    }
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if ((style & kFrameStyles) != kFrameStyles) {
        SetWindowLongPtrW(hwnd, GWL_STYLE, style | kFrameStyles);
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                         SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
    // Hide the 1px DWM frame line over the transparent shadow margin.
    const DWORD none = kDwmwaColorNone;
    DwmSetWindowAttribute(hwnd, kDwmwaBorderColor, &none, sizeof(none));
}

}  // namespace winframe_native

void WindowFrameNative::ensureNativeFrame() {
    winframe_native::applyFrame(m_hwnd);
}

bool WindowFrameNative::handleNcCalcSize(void* message, qintptr* result) {
    auto* msg = static_cast<MSG*>(message);
    if (!msg->wParam) {
        // wParam FALSE: keep the whole window rect as the client area.
        *result = 0;
        return true;
    }
    auto* params = reinterpret_cast<NCCALCSIZE_PARAMS*>(msg->lParam);
    if (!params) {
        return false;
    }
    winframe::Rect mon;
    winframe::Rect work;
    const bool zoomed = IsZoomed(msg->hwnd) != FALSE;
    if (zoomed && winframe_native::monitorWork(msg->hwnd, &mon, &work)) {
        // Maximized: the client area is exactly the work area, so no 8px
        // shadow/frame gap is left on any edge (vertical taskbar aware).
        params->rgrc[0] =
            winframe_native::rectToNative(work);
    }
    *result = 0;
    return true;
}

bool WindowFrameNative::handleGetMinMaxInfo(void* message, qintptr* result) {
    auto* msg = static_cast<MSG*>(message);
    auto* mi = reinterpret_cast<MINMAXINFO*>(msg->lParam);
    winframe::Rect mon;
    winframe::Rect work;
    if (!mi || !winframe_native::monitorWork(msg->hwnd, &mon, &work)) {
        return false;
    }
    const winframe::MaxInfo info = winframe::maxInfoFor(mon, work);
    mi->ptMaxPosition.x = info.x;
    mi->ptMaxPosition.y = info.y;
    mi->ptMaxSize.x = info.w;
    mi->ptMaxSize.y = info.h;
    *result = 0;
    return true;
}

#else

namespace winframe_native {
void applyFrame(quintptr) {}
}  // namespace winframe_native

void WindowFrameNative::ensureNativeFrame() {}

bool WindowFrameNative::handleNcCalcSize(void*, qintptr*) { return false; }

bool WindowFrameNative::handleGetMinMaxInfo(void*, qintptr*) {
    return false;
}

#endif
