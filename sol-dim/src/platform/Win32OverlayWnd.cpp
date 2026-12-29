#include "platform/Win32OverlayImpl.h"

#ifdef Q_OS_WIN

namespace sdim {
namespace {

const wchar_t kOverlayClass[] = L"SolDimOverlay";
const wchar_t kColorProp[] = L"SolDimColor";

LRESULT CALLBACK overlayProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  if (msg == WM_ERASEBKGND) return 1;
  if (msg == WM_PAINT) {
    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc{};
    GetClientRect(hwnd, &rc);
    const ULONG_PTR raw =
        reinterpret_cast<ULONG_PTR>(GetPropW(hwnd, kColorProp));
    SetDCBrushColor(hdc, COLORREF(raw));
    FillRect(hdc, &rc, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    EndPaint(hwnd, &ps);
    return 0;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

ATOM ensureOverlayClass() {
  static ATOM atom = 0;
  if (atom != 0) return atom;
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = overlayProc;
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.lpszClassName = kOverlayClass;
  atom = RegisterClassExW(&wc);
  return atom;
}

}  // namespace

namespace w32ov {

HWND createWindow() {
  ensureOverlayClass();
  return CreateWindowExW(
      WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE |
          WS_EX_TOPMOST,
      kOverlayClass, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr,
      GetModuleHandleW(nullptr), nullptr);
}

void destroy(Win32Backend::Overlay* ov) {
  if (ov->hwnd != nullptr) DestroyWindow(ov->hwnd);
  delete ov;
}

}  // namespace w32ov

}  // namespace sdim

#endif  // Q_OS_WIN
