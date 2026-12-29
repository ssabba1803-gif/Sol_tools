#include "Check.h"
#include "core/HotkeySpec.h"
#include "core/SettingsStore.h"

using namespace sdim;

int main() {
  const HotkeySpec f7 = parseHotkey(QStringLiteral("F7"));
  CHECK(f7.valid);
  CHECK(f7.mods == 0);
  CHECK(f7.keyCode == 0x76);
  CHECK(f7.canonical == QStringLiteral("F7"));

  const HotkeySpec cad = parseHotkey(QStringLiteral("Ctrl+Alt+D"));
  CHECK(cad.valid);
  CHECK(cad.mods == (HkCtrl | HkAlt));
  CHECK(cad.keyCode == 'D');
  CHECK(cad.canonical == QStringLiteral("Ctrl+Alt+D"));

  const HotkeySpec loose = parseHotkey(QStringLiteral("  ctrl + alt + d  "));
  CHECK(loose.valid && loose.canonical == QStringLiteral("Ctrl+Alt+D"));
  const HotkeySpec reordered = parseHotkey(QStringLiteral("Alt+Ctrl+D"));
  CHECK(reordered.canonical == QStringLiteral("Ctrl+Alt+D"));
  const HotkeySpec dupMod = parseHotkey(QStringLiteral("Ctrl+Ctrl+Alt+D"));
  CHECK(dupMod.canonical == QStringLiteral("Ctrl+Alt+D"));
  const HotkeySpec shifted = parseHotkey(QStringLiteral("Shift+F12"));
  CHECK(shifted.valid && shifted.keyCode == 0x7B);
  CHECK(shifted.canonical == QStringLiteral("Shift+F12"));
  CHECK(parseHotkey(QStringLiteral("F24")).valid);
  CHECK(parseHotkey(QStringLiteral("F1")).keyCode == 0x70);
  CHECK(!parseHotkey(QStringLiteral("F0")).valid);
  CHECK(!parseHotkey(QStringLiteral("F25")).valid);
  // Single character/digit without modifiers is blocked; F1-F24 is allowed.
  CHECK(!parseHotkey(QStringLiteral("z")).valid);
  CHECK(!parseHotkey(QStringLiteral("Z")).valid);
  CHECK(!parseHotkey(QStringLiteral("5")).valid);
  CHECK(!parseHotkey(QStringLiteral("0")).valid);
  CHECK(!parseHotkey(QStringLiteral("z")).error.isEmpty());
  const HotkeySpec ctrlZ = parseHotkey(QStringLiteral("Ctrl+z"));
  CHECK(ctrlZ.valid && ctrlZ.canonical == QStringLiteral("Ctrl+Z") &&
        ctrlZ.keyCode == 'Z');
  const HotkeySpec altFive = parseHotkey(QStringLiteral("Alt+5"));
  CHECK(altFive.valid && altFive.canonical == QStringLiteral("Alt+5"));
  const HotkeySpec winZ = parseHotkey(QStringLiteral("Win+Z"));
  CHECK(winZ.valid && winZ.canonical == QStringLiteral("Win+Z"));
  CHECK(parseHotkey(QStringLiteral("Meta+D")).canonical ==
        QStringLiteral("Win+D"));
  CHECK(parseHotkey(QStringLiteral("Win+Shift+Q")).canonical ==
        QStringLiteral("Shift+Win+Q"));
  CHECK(parseHotkey(QStringLiteral("Control+A")).canonical ==
        QStringLiteral("Ctrl+A"));

  CHECK(!parseHotkey(QString()).valid);
  CHECK(!parseHotkey(QStringLiteral("Ctrl")).valid);
  CHECK(!parseHotkey(QStringLiteral("Ctrl+Alt")).valid);
  CHECK(!parseHotkey(QStringLiteral("Ctrl+")).valid);
  CHECK(!parseHotkey(QStringLiteral("+D")).valid);
  CHECK(!parseHotkey(QStringLiteral("Ctrl++D")).valid);
  CHECK(!parseHotkey(QStringLiteral("Ctrl+Alt+Delete")).valid);
  CHECK(!parseHotkey(QStringLiteral("Ctrl+Alt+Space")).valid);
  CHECK(!parseHotkey(QStringLiteral("banana")).valid);
  CHECK(!parseHotkey(QStringLiteral("D+Ctrl")).valid);
  CHECK(!parseHotkey(QString(70, QLatin1Char('A'))).valid);
  CHECK(!parseHotkey(QStringLiteral("Ctrl+Alt+F25")).valid);
  CHECK(!parseHotkey(QStringLiteral("F7+")).valid);

  CHECK(canonicalHotkey(QStringLiteral("ctrl+alt+d")) ==
        QStringLiteral("Ctrl+Alt+D"));
  CHECK(canonicalHotkey(QStringLiteral("bogus")).isEmpty());

  CHECK(hotkeysConflict(QStringLiteral("Ctrl+Alt+D"),
                        QStringLiteral("ctrl+alt+d")));
  CHECK(hotkeysConflict(QStringLiteral("F7"), QStringLiteral("f7")));
  CHECK(!hotkeysConflict(QStringLiteral("F7"), QStringLiteral("Ctrl+Alt+D")));
  CHECK(!hotkeysConflict(QStringLiteral("bogus"), QStringLiteral("F7")));
  CHECK(!hotkeysConflict(QStringLiteral("Ctrl+A"), QStringLiteral("Alt+A")));
  CHECK(!hotkeysConflict(QStringLiteral("Shift+A"), QStringLiteral("A")));
  CHECK(!hotkeyConflictMessage(QStringLiteral("f7"), QStringLiteral("F7"))
             .isEmpty());
  CHECK(hotkeyConflictMessage(QStringLiteral("F7"),
                              QStringLiteral("Ctrl+Alt+D")).isEmpty());
  CHECK(parseHotkey(QStringLiteral("Ctrl+Alt+D")).error.isEmpty());
  CHECK(!parseHotkey(QStringLiteral("bogus")).error.isEmpty());

  // Settings load sanitises stored modifierless single-char hotkeys too.
  DimConfig stored;
  stored.popupHotkey = QStringLiteral("Z");
  stored.toggleHotkey = QStringLiteral("5");
  const DimConfig cleaned = sanitizedConfig(stored);
  CHECK(cleaned.popupHotkey == QStringLiteral("F7"));
  CHECK(cleaned.toggleHotkey == QStringLiteral("Ctrl+Alt+D"));
  return finishTest("sol_dim_hotkeys_tests");
}
