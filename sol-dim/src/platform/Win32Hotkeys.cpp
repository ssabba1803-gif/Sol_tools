#include "platform/Win32Backend.h"

#ifdef Q_OS_WIN

#include "core/HotkeySpec.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#ifndef MOD_NOREPEAT
#define MOD_NOREPEAT 0x4000
#endif

namespace sdim {
namespace {

constexpr int kIdPopup = 0x5101;
constexpr int kIdToggle = 0x5102;

UINT toWinMods(int mods) {
  UINT m = MOD_NOREPEAT;
  if (mods & HkCtrl) m |= MOD_CONTROL;
  if (mods & HkAlt) m |= MOD_ALT;
  if (mods & HkShift) m |= MOD_SHIFT;
  if (mods & HkWin) m |= MOD_WIN;
  return m;
}

bool failHotkey(QString* error, const QString& message) {
  if (error) *error = message;
  return false;
}

}  // namespace

void Win32Backend::setHotkeyHandler(HotkeyHandler handler) {
  handler_ = std::move(handler);
}

bool Win32Backend::registerHotkeys(const QString& popup, const QString& toggle,
                                   QString* error) {
  unregisterHotkeys();
  const HotkeySpec p = parseHotkey(popup);
  const HotkeySpec t = parseHotkey(toggle);
  if (!p.valid) return failHotkey(error, p.error);
  if (!t.valid) return failHotkey(error, t.error);
  if (!RegisterHotKey(nullptr, kIdPopup, toWinMods(p.mods), UINT(p.keyCode))) {
    return failHotkey(
        error,
        QStringLiteral("설정 팝업 단축키(%1)를 등록하지 못했습니다. 다른 "
                       "프로그램이 사용 중일 수 있습니다.")
            .arg(p.canonical));
  }
  if (!RegisterHotKey(nullptr, kIdToggle, toWinMods(t.mods),
                      UINT(t.keyCode))) {
    UnregisterHotKey(nullptr, kIdPopup);
    return failHotkey(
        error,
        QStringLiteral("오버레이 단축키(%1)를 등록하지 못했습니다. 다른 "
                       "프로그램이 사용 중일 수 있습니다.")
            .arg(t.canonical));
  }
  popupVk_ = p.keyCode;
  toggleVk_ = t.keyCode;
  return true;
}

void Win32Backend::unregisterHotkeys() {
  if (popupVk_ != 0) {
    UnregisterHotKey(nullptr, kIdPopup);
    popupVk_ = 0;
  }
  if (toggleVk_ != 0) {
    UnregisterHotKey(nullptr, kIdToggle);
    toggleVk_ = 0;
  }
}

bool Win32Backend::nativeEventFilter(const QByteArray& eventType,
                                     void* message, qintptr* result) {
  Q_UNUSED(eventType);
  Q_UNUSED(result);
  const MSG* msg = static_cast<const MSG*>(message);
  if (msg == nullptr || msg->message != WM_HOTKEY) return false;
  const int id = int(msg->wParam);
  if (id != kIdPopup && id != kIdToggle) return false;
  if (!handler_) return false;
  handler_(id == kIdPopup ? HotkeyAction::TogglePopup
                          : HotkeyAction::ToggleOverlay);
  return true;
}

}  // namespace sdim

#endif  // Q_OS_WIN
