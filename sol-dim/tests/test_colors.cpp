#include "Check.h"
#include "core/DimColor.h"

using namespace sdim;

int main() {
  CHECK(clampDarkness(0) == kMinDarkness);
  CHECK(clampDarkness(10) == 10);
  CHECK(clampDarkness(35) == 35);
  CHECK(clampDarkness(70) == 70);
  CHECK(clampDarkness(71) == kMaxDarkness);
  CHECK(clampDarkness(-999) == kMinDarkness);

  const Rgba low = overlayColor(10, ColorPreset::Neutral);
  const Rgba mid = overlayColor(35, ColorPreset::Neutral);
  const Rgba high = overlayColor(70, ColorPreset::Neutral);
  CHECK(low.a == 26);
  CHECK(mid.a == 89);
  CHECK(high.a == 179);
  CHECK(low.a < mid.a && mid.a < high.a);

  for (int i = 0; i < 3; ++i) {
    const auto p = static_cast<ColorPreset>(i);
    const Rgba c = overlayColor(40, p);
    CHECK(c.r >= 0 && c.r <= 255);
    CHECK(c.g >= 0 && c.g <= 255);
    CHECK(c.b >= 0 && c.b <= 255);
    CHECK(c.a > 0 && c.a < 255);
  }

  const Rgba n = presetBase(ColorPreset::Neutral);
  const Rgba a = presetBase(ColorPreset::Amber);
  const Rgba p = presetBase(ColorPreset::Purple);
  CHECK(n != a && a != p && n != p);
  CHECK(a.r > a.b);
  CHECK(p.b > p.r && p.b > p.g);

  CHECK(presetId(ColorPreset::Neutral) == QStringLiteral("neutral"));
  CHECK(presetId(ColorPreset::Amber) == QStringLiteral("amber"));
  CHECK(presetId(ColorPreset::Purple) == QStringLiteral("purple"));
  CHECK(presetFromId(QStringLiteral("amber")) == ColorPreset::Amber);
  CHECK(presetFromId(QStringLiteral(" PURPLE ")) == ColorPreset::Purple);
  CHECK(presetFromId(QStringLiteral("rainbow")) == ColorPreset::Neutral);
  CHECK(presetFromId(QString()) == ColorPreset::Neutral);
  CHECK(!presetLabel(ColorPreset::Neutral).isEmpty());
  CHECK(!presetLabel(ColorPreset::Amber).isEmpty());
  CHECK(!presetLabel(ColorPreset::Purple).isEmpty());
  CHECK(presetLabel(ColorPreset::Purple) != presetLabel(ColorPreset::Amber));
  return finishTest("sol_dim_colors_tests");
}
