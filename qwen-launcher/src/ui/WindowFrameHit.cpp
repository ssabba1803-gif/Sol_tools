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

// WM_NCHITTEST: DPI-scaled 8-direction resize border first (top border wins
// over the caption), then the caption band (title/path row) unless an
// interactive control is under the cursor (capsule buttons, tabs, fields).
bool WindowFrameNative::handleNcHitTest(void* message, qintptr* result) {
    auto* msg = static_cast<MSG*>(message);
    if (IsIconic(msg->hwnd)) {
        return false;
    }
    RECT wr{};
    if (!GetWindowRect(msg->hwnd, &wr)) {
        return false;
    }
    const int px = int(GET_X_LPARAM(msg->lParam)) - int(wr.left);
    const int py = int(GET_Y_LPARAM(msg->lParam)) - int(wr.top);
    const int w = int(wr.right - wr.left);
    const int h = int(wr.bottom - wr.top);
    const bool zoomed = IsZoomed(msg->hwnd) != FALSE;
    const int dpi = int(dpiForWindow(msg->hwnd));
    const int border = winframe::resizeBorder(dpi);
    const winframe::Hit edge =
        winframe::frameHitTest(px, py, w, h, border, zoomed);
    if (edge != winframe::Hit::Client) {
        *result = toLResult(edge);
        return true;
    }
    qreal dpr = m_window->devicePixelRatioF();
    if (dpr <= 0.0) {
        dpr = 1.0;
    }
    const QPoint logical(int(px / dpr), int(py / dpr));
    if (windowFrameAllowsCaption(m_window, m_captionNames, logical)) {
        *result = HTCAPTION;
        return true;
    }
    return false;
}

#else

bool WindowFrameNative::handleNcHitTest(void*, qintptr*) { return false; }

#endif
