#pragma once

#include <QString>

#include "core/HotkeySpec.h"
#include "platform/WindowBackend.h"

inline bool failWith(QString* error, const QString& message) {
  if (error) *error = message;
  return false;
}

// Test backend mimicking Win32Backend's hotkey registration semantics.
class FakeBackend : public sdim::WindowBackend {
 public:
  QString name() const override { return QStringLiteral("fake"); }
  sdim::Snapshot capture() override {
    ++captureCount;
    return snapshot;
  }
  void syncOverlays(const QList<sdim::OverlaySpec>& specs) override {
    ++syncCount;
    lastSynced = specs;
  }
  void clearOverlays() override {}
  bool registerHotkeys(const QString& popup, const QString& toggle,
                       QString* error) override {
    popupHotkey.clear();
    toggleHotkey.clear();
    if (failAll || popup == failSpec || toggle == failSpec) {
      return failWith(error, QStringLiteral("등록 실패(테스트)"));
    }
    const sdim::HotkeySpec p = sdim::parseHotkey(popup);
    const sdim::HotkeySpec t = sdim::parseHotkey(toggle);
    if (!p.valid) return failWith(error, p.error);
    if (!t.valid) return failWith(error, t.error);
    if (sdim::hotkeysConflict(p.canonical, t.canonical)) {
      return failWith(error,
                      sdim::hotkeyConflictMessage(p.canonical, t.canonical));
    }
    popupHotkey = p.canonical;
    toggleHotkey = t.canonical;
    return true;
  }
  void unregisterHotkeys() override {
    popupHotkey.clear();
    toggleHotkey.clear();
  }
  void setHotkeyHandler(sdim::HotkeyHandler h) override { handler = h; }
  bool autostartEnabled() const override { return autostart; }
  bool setAutostart(bool on) override {
    autostart = on;
    return true;
  }

  bool failAll = false;
  QString failSpec;
  QString popupHotkey;
  QString toggleHotkey;
  bool autostart = true;
  sdim::HotkeyHandler handler;
  sdim::Snapshot snapshot;
  int captureCount = 0;
  int syncCount = 0;
  QList<sdim::OverlaySpec> lastSynced;
};
