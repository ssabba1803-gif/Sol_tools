#include "platform/Win32OverlayImpl.h"

#ifdef Q_OS_WIN

namespace sdim {
namespace w32ov {
namespace {

const wchar_t kColorProp[] = L"SolDimColor";

void applyRegion(HWND hwnd, const OverlaySpec& spec,
                 const QVector<RECT>& local) {
  const bool full = local.size() == 1 && local.at(0).left == 0 &&
                    local.at(0).top == 0 && local.at(0).right == spec.rect.w &&
                    local.at(0).bottom == spec.rect.h;
  if (full) {
    SetWindowRgn(hwnd, nullptr, TRUE);
    return;
  }
  HRGN rgn = CreateRectRgn(0, 0, 0, 0);
  for (const RECT& lr : local) {
    HRGN piece = CreateRectRgn(lr.left, lr.top, lr.right, lr.bottom);
    if (piece == nullptr) continue;
    CombineRgn(rgn, rgn, piece, RGN_OR);
    DeleteObject(piece);
  }
  SetWindowRgn(hwnd, rgn, TRUE);
}

}  // namespace

void apply(Win32Backend::Overlay* ov, const OverlaySpec& spec) {
  QVector<RECT> local;
  local.reserve(spec.visible.size());
  for (const Rect& r : spec.visible) {
    RECT lr{};
    lr.left = r.x - spec.rect.x;
    lr.top = r.y - spec.rect.y;
    lr.right = lr.left + r.w;
    lr.bottom = lr.top + r.h;
    local.append(lr);
  }
  const COLORREF color = RGB(spec.color.r, spec.color.g, spec.color.b);
  RECT cur{};
  GetWindowRect(ov->hwnd, &cur);
  const bool shown = IsWindowVisible(ov->hwnd) != FALSE;
  const bool sameGeom = cur.left == spec.rect.x && cur.top == spec.rect.y &&
                        (cur.right - cur.left) == spec.rect.w &&
                        (cur.bottom - cur.top) == spec.rect.h;
  const bool sameColor = ov->color == color && ov->alpha == UINT(spec.color.a);
  if (shown && sameGeom && sameColor && ov->visible == local) return;
  ov->color = color;
  ov->alpha = UINT(spec.color.a);
  ov->visible = local;
  SetPropW(ov->hwnd, kColorProp,
           reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(color)));
  SetLayeredWindowAttributes(ov->hwnd, 0, BYTE(spec.color.a), LWA_ALPHA);
  applyRegion(ov->hwnd, spec, local);
  SetWindowPos(ov->hwnd, HWND_TOPMOST, spec.rect.x, spec.rect.y, spec.rect.w,
               spec.rect.h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
  InvalidateRect(ov->hwnd, nullptr, TRUE);
}

}  // namespace w32ov

}  // namespace sdim

#endif  // Q_OS_WIN
