#include "platform/StubBackend.h"

#include "core/HotkeySpec.h"

namespace sdim {
namespace {

bool failHotkey(QString* error, const QString& message) {
  if (error) *error = message;
  return false;
}

}  // namespace

QString StubBackend::name() const { return QStringLiteral("stub"); }

Snapshot StubBackend::capture() {
  Snapshot snap;
  return snap;
}

void StubBackend::syncOverlays(const QList<OverlaySpec>& specs) {
  overlays_ = specs;
}

void StubBackend::clearOverlays() { overlays_.clear(); }

bool StubBackend::registerHotkeys(const QString& popup, const QString& toggle,
                                  QString* error) {
  const HotkeySpec p = parseHotkey(popup);
  const HotkeySpec t = parseHotkey(toggle);
  if (!p.valid) return failHotkey(error, p.error);
  if (!t.valid) return failHotkey(error, t.error);
  if (hotkeysConflict(p.canonical, t.canonical)) {
    return failHotkey(error, hotkeyConflictMessage(p.canonical, t.canonical));
  }
  popupHotkey_ = p.canonical;
  toggleHotkey_ = t.canonical;
  return true;
}

void StubBackend::unregisterHotkeys() {
  popupHotkey_.clear();
  toggleHotkey_.clear();
}

void StubBackend::setHotkeyHandler(HotkeyHandler handler) {
  handler_ = std::move(handler);
}

bool StubBackend::autostartEnabled() const { return autostart_; }

bool StubBackend::setAutostart(bool on) {
  autostart_ = on;
  return true;
}

}  // namespace sdim
