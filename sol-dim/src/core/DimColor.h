#pragma once

#include "core/Types.h"

namespace sdim {

constexpr int kMinDarkness = 10;
constexpr int kMaxDarkness = 70;
constexpr int kDefaultDarkness = 35;

int clampDarkness(int percent);

// RGB tint of the overlay before alpha is applied.
Rgba presetBase(ColorPreset preset);

// Final overlay colour: alpha encodes requested darkness (10%..70%).
Rgba overlayColor(int darknessPercent, ColorPreset preset);

QString presetId(ColorPreset preset);
ColorPreset presetFromId(const QString& id);
QString presetLabel(ColorPreset preset);

}  // namespace sdim
