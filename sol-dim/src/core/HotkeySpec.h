#pragma once

#include <QString>

namespace sdim {

enum HotkeyModBit { HkCtrl = 1, HkAlt = 2, HkShift = 4, HkWin = 8 };

struct HotkeySpec {
  bool valid = false;
  int mods = 0;
  int keyCode = 0;      // Windows virtual-key value; pure data
  QString canonical;    // e.g. "F7", "Ctrl+Alt+D"
  QString error;
};

// Accepted keys: A-Z, 0-9, F1-F24. Modifiers: Ctrl, Alt, Shift, Win.
HotkeySpec parseHotkey(const QString& text);
QString canonicalHotkey(const QString& text);
bool hotkeysConflict(const QString& a, const QString& b);
QString hotkeyConflictMessage(const QString& popup, const QString& toggle);

}  // namespace sdim
