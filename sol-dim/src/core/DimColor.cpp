#include "core/DimColor.h"

#include <QtMath>

namespace sdim {

int clampDarkness(int percent) {
  return qBound(kMinDarkness, percent, kMaxDarkness);
}

Rgba presetBase(ColorPreset preset) {
  if (preset == ColorPreset::Amber) return Rgba{44, 28, 10, 0};
  if (preset == ColorPreset::Purple) return Rgba{26, 16, 48, 0};
  return Rgba{12, 12, 16, 0};
}

Rgba overlayColor(int darknessPercent, ColorPreset preset) {
  const int d = clampDarkness(darknessPercent);
  Rgba c = presetBase(preset);
  c.a = qRound(d * 255.0 / 100.0);
  return c;
}

QString presetId(ColorPreset preset) {
  if (preset == ColorPreset::Amber) return QStringLiteral("amber");
  if (preset == ColorPreset::Purple) return QStringLiteral("purple");
  return QStringLiteral("neutral");
}

ColorPreset presetFromId(const QString& id) {
  const QString v = id.trimmed().toLower();
  if (v == QStringLiteral("amber")) return ColorPreset::Amber;
  if (v == QStringLiteral("purple")) return ColorPreset::Purple;
  return ColorPreset::Neutral;
}

QString presetLabel(ColorPreset preset) {
  if (preset == ColorPreset::Amber) return QStringLiteral("따뜻한 앰버");
  if (preset == ColorPreset::Purple) return QStringLiteral("살짝 보라");
  return QStringLiteral("중립 다크");
}

}  // namespace sdim
