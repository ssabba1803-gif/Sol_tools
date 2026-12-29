#pragma once

#include "platform/WindowBackend.h"

namespace sdim {

// Non-Windows safe stub: no OS overlays, no hotkeys, no autostart entry.
// Keeps the rest of the application (and offscreen smoke tests) runnable.
class StubBackend : public WindowBackend {
 public:
  QString name() const override;
  Snapshot capture() override;
  void syncOverlays(const QList<OverlaySpec>& specs) override;
  void clearOverlays() override;
  bool registerHotkeys(const QString& popup, const QString& toggle,
                       QString* error) override;
  void unregisterHotkeys() override;
  void setHotkeyHandler(HotkeyHandler handler) override;
  bool autostartEnabled() const override;
  bool setAutostart(bool on) override;

  const QList<OverlaySpec>& lastOverlays() const { return overlays_; }
  QString popupHotkey() const { return popupHotkey_; }
  QString toggleHotkey() const { return toggleHotkey_; }

 private:
  QList<OverlaySpec> overlays_;
  HotkeyHandler handler_;
  QString popupHotkey_;
  QString toggleHotkey_;
  bool autostart_ = false;
};

}  // namespace sdim
