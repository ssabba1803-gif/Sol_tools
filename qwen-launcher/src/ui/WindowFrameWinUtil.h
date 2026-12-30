#pragma once

#include <QtGlobal>

// Applies the Win32 frame styles (WS_THICKFRAME/WS_MAXIMIZEBOX/...) to a
// frameless window handle. No-op on non-Windows platforms.
namespace winframe_native {
void applyFrame(quintptr hwnd);
// Square (DONOTROUND) corners while maximized, DWM default when restored.
void setCornerPreference(quintptr hwnd, bool square);
// Pins a maximized window rectangle to the monitor work area (0px gap).
void fitWorkArea(quintptr hwnd);
}  // namespace winframe_native
