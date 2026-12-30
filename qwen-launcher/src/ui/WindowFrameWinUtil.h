#pragma once

#include <QtGlobal>

// Applies the Win32 frame styles (WS_THICKFRAME/WS_MAXIMIZEBOX/...) to a
// frameless window handle. No-op on non-Windows platforms.
namespace winframe_native {
void applyFrame(quintptr hwnd);
}  // namespace winframe_native
