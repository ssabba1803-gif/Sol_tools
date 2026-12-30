#include "platform/Win32OverlayImpl.h"

#ifdef Q_OS_WIN

namespace sdim {
namespace w32ov {
namespace {

const wchar_t kColorProp[] = L"SolDimColor";

bool sameRects(const QVector<RECT>& a, const QVector<RECT>& b) {
  if (a.size() != b.size()) return false;
  for (int i = 0; i < a.size(); ++i) {
    const RECT& x = a.at(i);
    const RECT& y = b.at(i);
    if (x.left != y.left || x.top != y.top || x.right != y.right ||
        x.bottom != y.bottom) {
      return false;
    }
  }
  return true;
}

bool applyRegion(HWND hwnd, const OverlaySpec& spec,
                 const QVector<RECT>& local) {
  const bool full = local.size() == 1 && local.at(0).left == 0 &&
                    local.at(0).top == 0 && local.at(0).right == spec.rect.w &&
                    local.at(0).bottom == spec.rect.h;
  if (full) return SetWindowRgn(hwnd, nullptr, TRUE) != 0;
  HRGN rgn = CreateRectRgn(0, 0, 0, 0);
  if (rgn == nullptr) return false;
  bool ok = true;
  for (const RECT& lr : local) {
    HRGN piece = CreateRectRgn(lr.left, lr.top, lr.right, lr.bottom);
    if (piece == nullptr) {
      ok = false;
      break;
    }
    const int mode = CombineRgn(rgn, rgn, piece, RGN_OR);
    DeleteObject(piece);
    if (mode == ERROR) {
      ok = false;
      break;
    }
  }
  if (!ok) {
    DeleteObject(rgn);
    return false;
  }
  if (SetWindowRgn(hwnd, rgn, TRUE) == 0) {
    DeleteObject(rgn);
    return false;
  }
  return true;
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
  const bool rectOk = GetWindowRect(ov->hwnd, &cur) != 0;
  const bool shown = IsWindowVisible(ov->hwnd) != FALSE;
  const bool sameGeom = rectOk && cur.left == spec.rect.x &&
                        cur.top == spec.rect.y &&
                        (cur.right - cur.left) == spec.rect.w &&
                        (cur.bottom - cur.top) == spec.rect.h;
  const bool sameColor = ov->color == color && ov->alpha == UINT(spec.color.a);
  if (shown && sameGeom && sameColor && sameRects(ov->visible, local)) return;
  // Update the cache only after every Win32 call succeeds; a failed region
  // or placement hides the overlay instead of leaving a full-screen mask.
  const bool ok = SetPropW(ov->hwnd, kColorProp,
                           reinterpret_cast<HANDLE>(
                               static_cast<ULONG_PTR>(color))) != 0 &&
                  SetLayeredWindowAttributes(ov->hwnd, 0, BYTE(spec.color.a),
                                             LWA_ALPHA) != 0 &&
                  applyRegion(ov->hwnd, spec, local) &&
                  SetWindowPos(ov->hwnd, HWND_TOPMOST, spec.rect.x,
                               spec.rect.y, spec.rect.w, spec.rect.h,
                               SWP_NOACTIVATE | SWP_SHOWWINDOW) != 0;
  if (!ok) {
    ShowWindow(ov->hwnd, SW_HIDE);
    ov->visible.clear();
    return;
  }
  ov->color = color;
  ov->alpha = UINT(spec.color.a);
  ov->visible = local;
  InvalidateRect(ov->hwnd, nullptr, TRUE);
}

}  // namespace w32ov

}  // namespace sdim

#endif  // Q_OS_WIN
