#pragma once

#include <QList>
#include <QString>
#include <QtGlobal>

namespace sdim {

struct Rect {
  int x = 0;
  int y = 0;
  int w = 0;
  int h = 0;
  bool empty() const { return w <= 0 || h <= 0; }
  qint64 area() const { return qint64(w) * qint64(h); }
  int right() const { return x + w; }
  int bottom() const { return y + h; }
};

inline bool operator==(const Rect& a, const Rect& b) {
  return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

inline bool operator!=(const Rect& a, const Rect& b) { return !(a == b); }

struct WindowInfo {
  quintptr id = 0;
  quint32 pid = 0;
  QString title;
  QString process;
  Rect rect;
  bool visible = false;
  bool iconic = false;
  bool tool = false;
  bool own = false;  // Sol Dim's own window (popup): never a target
};

struct Snapshot {
  QList<WindowInfo> windows;  // z-order: top-most first
  Rect bounds;                // virtual desktop bounds (empty = no clamp)
};

enum class MatchField { Any = 0, Title = 1, Process = 2 };

struct Rule {
  QString pattern;
  MatchField field = MatchField::Any;
};

inline bool operator==(const Rule& a, const Rule& b) {
  return a.pattern == b.pattern && a.field == b.field;
}

inline bool operator!=(const Rule& a, const Rule& b) { return !(a == b); }

enum class ColorPreset { Neutral = 0, Amber = 1, Purple = 2 };

struct Rgba {
  int r = 0;
  int g = 0;
  int b = 0;
  int a = 0;
};

inline bool operator==(const Rgba& a, const Rgba& b) {
  return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

inline bool operator!=(const Rgba& a, const Rgba& b) { return !(a == b); }

struct DimConfig {
  int darkness = 35;
  ColorPreset preset = ColorPreset::Neutral;
  bool enabled = true;
  QList<Rule> rules;
  QString popupHotkey = QStringLiteral("F7");
  QString toggleHotkey = QStringLiteral("Ctrl+Alt+D");
  bool autostart = true;
};

struct OverlaySpec {
  quintptr windowId = 0;
  Rect rect;                // overlay window bounds (clamped target)
  QList<Rect> visible;      // screen-space rects to actually paint
  Rgba color;
};

inline bool operator==(const OverlaySpec& a, const OverlaySpec& b) {
  return a.windowId == b.windowId && a.rect == b.rect &&
         a.visible == b.visible && a.color == b.color;
}

inline bool operator!=(const OverlaySpec& a, const OverlaySpec& b) {
  return !(a == b);
}

struct WindowCandidate {
  QString title;
  QString process;
  bool targeted = false;
};

}  // namespace sdim
