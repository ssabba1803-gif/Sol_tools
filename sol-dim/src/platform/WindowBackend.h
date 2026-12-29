#pragma once

#include <functional>

#include "core/Types.h"

namespace sdim {

enum class HotkeyAction { TogglePopup = 0, ToggleOverlay = 1 };
using HotkeyHandler = std::function<void(HotkeyAction)>;

// Platform boundary. The Win32 implementation only uses read-only window
// queries (EnumWindows, GetWindowTextW, GetWindowThreadProcessId,
// GetWindowRect, IsIconic, IsWindowVisible) plus separate click-through
// overlay windows owned by this process. Nothing is ever injected into a
// target process.
class WindowBackend {
 public:
  virtual ~WindowBackend() = default;
  virtual QString name() const = 0;
  virtual Snapshot capture() = 0;
  virtual void syncOverlays(const QList<OverlaySpec>& specs) = 0;
  virtual void clearOverlays() = 0;
  virtual bool registerHotkeys(const QString& popup, const QString& toggle,
                               QString* error) = 0;
  virtual void unregisterHotkeys() = 0;
  virtual void setHotkeyHandler(HotkeyHandler handler) = 0;
  virtual bool autostartEnabled() const = 0;
  virtual bool setAutostart(bool on) = 0;
};

WindowBackend* createPlatformBackend();

}  // namespace sdim
