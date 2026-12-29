#pragma once

struct NotifyAction {
  bool badge = false;  // window/tray icon badge dot
  bool flash = false;  // taskbar flash (QApplication::alert)
  bool toast = false;  // OS toast popup (presentation-unsafe)
};

namespace notify {

// Quiet by default: presentation-safe badge + taskbar flash, no popup.
NotifyAction decide(bool quietNotify, bool toastPopup, bool windowActive,
                    bool ok);

}  // namespace notify
