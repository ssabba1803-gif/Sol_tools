#include "ui/WindowFrameNative.h"

#include "core/WindowFrameGeom.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>

namespace {

// Resolves GetDpiForWindow dynamically (works with any SDK / WINVER) and
// falls back to 96 DPI.
UINT dpiForWindow(HWND hwnd) {
    using Fn = UINT(WINAPI*)(HWND);
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) {
        return 96;
    }
    auto fn = reinterpret_cast<Fn>(GetProcAddress(user32, "GetDpiForWindow"));
    if (!fn) {
        return 96;
    }
    const UINT dpi = fn(hwnd);
    return dpi > 0 ? dpi : 96;
}

LRESULT toLResult(winframe::Hit hit) {
    switch (hit) {
        case winframe::Hit::Caption: return HTCAPTION;
        case winframe::Hit::Left: return HTLEFT;
        case winframe::Hit::Right: return HTRIGHT;
        case winframe::Hit::Top: return HTTOP;
        case winframe::Hit::Bottom: return HTBOTTOM;
        case winframe::Hit::TopLeft: return HTTOPLEFT;
        case winframe::Hit::TopRight: return HTTOPRIGHT;
        case winframe::Hit::BottomLeft: return HTBOTTOMLEFT;
        case winframe::Hit::BottomRight: return HTBOTTOMRIGHT;
        default: return HTCLIENT;
    }
}

}  // namespace

// WM_NCHITTEST: coordinates are made client-relative with ScreenToClient so
// the maximized window rect (work area, no invisible border) matches Qt's
// logical widget coordinates. Interactive controls (capsule buttons, tabs,
// fields) always win and stay HTCLIENT, then the DPI-scaled resize border
// (top border wins over the caption), then the caption drag band.
bool WindowFrameNative::handleNcHitTest(void* message, qintptr* result) {
    auto* msg = static_cast<MSG*>(message);
    if (IsIconic(msg->hwnd)) {
        return false;
    }
    POINT pt{ GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam) };
    RECT cr{};
    if (!ScreenToClient(msg->hwnd, &pt) || !GetClientRect(msg->hwnd, &cr)) {
        return false;
    }
    const int px = int(pt.x);
    const int py = int(pt.y);
    const int w = int(cr.right - cr.left);
    const int h = int(cr.bottom - cr.top);
    if (px < 0 || py < 0 || px >= w || py >= h) {
        return false;
    }
    const bool zoomed = IsZoomed(msg->hwnd) != FALSE;
    const int dpi = int(dpiForWindow(msg->hwnd));
    const int border = winframe::resizeBorder(dpi);
    qreal dpr = m_window->devicePixelRatioF();
    if (dpr <= 0.0) {
        dpr = 1.0;
    }
    const QPoint logical(int(px / dpr), int(py / dpr));
    const bool interactive = windowFrameIsInteractive(m_window, logical);
    const bool caption = !interactive
        && windowFrameAllowsCaption(m_window, m_captionNames, logical);
    *result = toLResult(winframe::resolveFrameHit(
        interactive, caption, px, py, w, h, border, zoomed));
    return true;
}

#else

bool WindowFrameNative::handleNcHitTest(void*, qintptr*) { return false; }

#endif
