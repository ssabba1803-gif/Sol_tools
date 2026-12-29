#pragma once

#include "core/Types.h"
#include "platform/Win32Backend.h"

#ifdef Q_OS_WIN
#include <QVector>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace sdim {

// Private state of one click-through layered overlay window.
struct Win32Backend::Overlay {
  HWND hwnd = nullptr;
  quintptr windowId = 0;
  RECT rect{0, 0, 0, 0};
  COLORREF color = 0;
  UINT alpha = 0;
  QVector<RECT> visible;
};

namespace w32ov {
HWND createWindow();
void apply(Win32Backend::Overlay* overlay, const OverlaySpec& spec);
void destroy(Win32Backend::Overlay* overlay);
}  // namespace w32ov

}  // namespace sdim
#endif
