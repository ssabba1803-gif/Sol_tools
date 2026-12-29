#include "platform/Win32OverlayImpl.h"

#ifdef Q_OS_WIN

namespace sdim {
namespace {

Win32Backend::Overlay* makeOverlay(quintptr windowId) {
  HWND hwnd = w32ov::createWindow();
  if (hwnd == nullptr) return nullptr;
  Win32Backend::Overlay* o = new Win32Backend::Overlay;
  o->windowId = windowId;
  o->hwnd = hwnd;
  return o;
}

}  // namespace

void Win32Backend::syncOverlays(const QList<OverlaySpec>& specs) {
  QList<Overlay*> active;
  for (const OverlaySpec& s : specs) {
    if (s.rect.empty() || s.visible.isEmpty()) continue;
    Overlay* found = nullptr;
    for (Overlay* o : overlays_) {
      if (o->windowId == s.windowId) {
        found = o;
        break;
      }
    }
    if (found == nullptr) found = makeOverlay(s.windowId);
    if (found == nullptr) continue;
    w32ov::apply(found, s);
    active.append(found);
  }
  for (Overlay* o : overlays_) {
    if (active.contains(o)) continue;
    w32ov::destroy(o);
  }
  overlays_ = active;
}

void Win32Backend::clearOverlays() {
  for (Overlay* o : overlays_) w32ov::destroy(o);
  overlays_.clear();
}

}  // namespace sdim

#endif  // Q_OS_WIN
