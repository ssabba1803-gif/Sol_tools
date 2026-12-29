#include "core/HotkeySpec.h"

#include <QStringList>

namespace sdim {
namespace {

int singleKeyCode(ushort u) {
  const bool letter = u >= 'A' && u <= 'Z';
  const bool digit = u >= '0' && u <= '9';
  return (letter || digit) ? int(u) : 0;
}

int keyCodeFromName(const QString& name) {
  const QString up = name.toUpper();
  if (up.size() == 1) return singleKeyCode(up.at(0).unicode());
  if (up.size() < 2 || up.at(0) != 'F') return 0;
  bool ok = false;
  const int n = up.mid(1).toInt(&ok);
  if (!ok || n < 1 || n > 24) return 0;
  return 0x70 + n - 1;
}

QString keyLabel(int keyCode) {
  if (keyCode >= 0x70 && keyCode <= 0x87) {
    return QStringLiteral("F%1").arg(keyCode - 0x70 + 1);
  }
  return QString(QChar(ushort(keyCode)));
}

QString buildCanonical(int mods, int keyCode) {
  QStringList parts;
  if (mods & HkCtrl) parts << QStringLiteral("Ctrl");
  if (mods & HkAlt) parts << QStringLiteral("Alt");
  if (mods & HkShift) parts << QStringLiteral("Shift");
  if (mods & HkWin) parts << QStringLiteral("Win");
  parts << keyLabel(keyCode);
  return parts.join('+');
}

}  // namespace

HotkeySpec parseHotkey(const QString& text) {
  HotkeySpec spec;
  const QString raw = text.trimmed();
  if (raw.isEmpty() || raw.size() > 64) {
    spec.error = QStringLiteral("단축키가 비어 있거나 너무 깁니다.");
    return spec;
  }
  const QStringList parts = raw.split('+');
  int mods = 0;
  QString keyToken;
  for (int i = 0; i < parts.size(); ++i) {
    const QString tok = parts.at(i).trimmed();
    if (tok.isEmpty()) {
      spec.error = QStringLiteral("'+' 위치가 올바르지 않습니다.");
      return spec;
    }
    const QString lower = tok.toLower();
    if (lower == QStringLiteral("ctrl") || lower == QStringLiteral("control")) {
      mods |= HkCtrl;
      continue;
    }
    if (lower == QStringLiteral("alt")) {
      mods |= HkAlt;
      continue;
    }
    if (lower == QStringLiteral("shift")) {
      mods |= HkShift;
      continue;
    }
    if (lower == QStringLiteral("win") || lower == QStringLiteral("meta")) {
      mods |= HkWin;
      continue;
    }
    if (i != parts.size() - 1 || !keyToken.isEmpty()) {
      spec.error = QStringLiteral("알 수 없는 키: %1").arg(tok);
      return spec;
    }
    keyToken = tok;
  }
  if (keyToken.isEmpty()) {
    spec.error = QStringLiteral("보조키만으로는 단축키가 될 수 없습니다.");
    return spec;
  }
  const int code = keyCodeFromName(keyToken);
  if (code == 0) {
    spec.error = QStringLiteral("지원하지 않는 키: %1").arg(keyToken);
    return spec;
  }
  const bool functionKey = code >= 0x70 && code <= 0x87;
  if (!functionKey && mods == 0) {
    spec.error = QStringLiteral(
        "F1~F24 외에는 Ctrl/Alt/Shift/Win 보조키가 필요합니다.");
    return spec;
  }
  spec.valid = true;
  spec.mods = mods;
  spec.keyCode = code;
  spec.canonical = buildCanonical(mods, code);
  spec.error.clear();
  return spec;
}

QString canonicalHotkey(const QString& text) {
  const HotkeySpec s = parseHotkey(text);
  return s.valid ? s.canonical : QString();
}

bool hotkeysConflict(const QString& a, const QString& b) {
  const HotkeySpec sa = parseHotkey(a);
  const HotkeySpec sb = parseHotkey(b);
  if (!sa.valid || !sb.valid) return false;
  return sa.mods == sb.mods && sa.keyCode == sb.keyCode;
}

QString hotkeyConflictMessage(const QString& popup, const QString& toggle) {
  if (!hotkeysConflict(popup, toggle)) return QString();
  return QStringLiteral("두 단축키가 겹칩니다: %1").arg(canonicalHotkey(popup));
}

}  // namespace sdim
