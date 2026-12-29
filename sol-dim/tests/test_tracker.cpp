#include "Check.h"
#include "TrackerAdvanced.h"
#include "core/DimColor.h"
#include "core/RectMath.h"
#include "core/RuleMatcher.h"
#include "core/WindowTracker.h"
#include "core/ZOrderClipper.h"

using namespace sdim;

namespace {

WindowInfo makeWin(quintptr id, const QString& title, const QString& proc,
                   const Rect& rect) {
  WindowInfo w;
  w.id = id;
  w.title = title;
  w.process = proc;
  w.rect = rect;
  w.visible = true;
  return w;
}

qint64 totalArea(const QList<Rect>& rects) {
  qint64 sum = 0;
  for (const Rect& r : rects) sum += r.area();
  return sum;
}

}  // namespace

int main() {
  Snapshot snap;
  snap.bounds = Rect{0, 0, 1920, 1080};
  const Rect rTarget{100, 100, 800, 600};
  const Rect rPartial{200, 200, 300, 300};
  WindowInfo target = makeWin(1, QStringLiteral("사내 메신저 - 홍길동"),
                              QStringLiteral("Messenger.exe"), rTarget);
  WindowInfo browser = makeWin(2, QStringLiteral("사내 포털 - Chrome"),
                               QStringLiteral("chrome.exe"), rPartial);

  DimConfig cfg;
  cfg.darkness = 35;
  cfg.preset = ColorPreset::Neutral;
  cfg.rules = {Rule{QStringLiteral("messenger.exe"), MatchField::Process}};

  snap.windows = {target};
  QList<OverlaySpec> specs = WindowTracker::evaluate(snap, cfg);
  CHECK(specs.size() == 1);
  CHECK(specs.at(0).windowId == 1);
  CHECK(specs.at(0).rect == rTarget);
  CHECK(specs.at(0).visible == QList<Rect>{rTarget});
  CHECK(specs.at(0).color == overlayColor(35, ColorPreset::Neutral));

  DimConfig off = cfg;
  off.enabled = false;
  CHECK(WindowTracker::evaluate(snap, off).isEmpty());
  DimConfig noRules = cfg;
  noRules.rules.clear();
  CHECK(WindowTracker::evaluate(snap, noRules).isEmpty());

  // Occluder above (non-target) clips the visible region.
  snap.windows = {browser, target};
  specs = WindowTracker::evaluate(snap, cfg);
  CHECK(specs.size() == 1);
  CHECK(specs.at(0).visible != QList<Rect>{rTarget});
  CHECK(totalArea(specs.at(0).visible) == rTarget.area() - rPartial.area());
  for (const Rect& r : specs.at(0).visible) {
    CHECK(intersectRect(r, rPartial).empty());
  }

  // Occluder below the target must not clip anything.
  snap.windows = {target, browser};
  specs = WindowTracker::evaluate(snap, cfg);
  CHECK(specs.size() == 1);
  CHECK(specs.at(0).visible == QList<Rect>{rTarget});

  // Both windows targeted: upper full, lower clipped by upper.
  DimConfig both;
  both.rules = {Rule{QStringLiteral("messenger.exe"), MatchField::Process},
                Rule{QStringLiteral("chrome.exe"), MatchField::Process}};
  snap.windows = {browser, target};
  specs = WindowTracker::evaluate(snap, both);
  CHECK(specs.size() == 2);
  CHECK(specs.at(0).windowId == 2);
  CHECK(specs.at(0).visible == QList<Rect>{rPartial});
  CHECK(specs.at(1).windowId == 1);
  CHECK(totalArea(specs.at(1).visible) == rTarget.area() - rPartial.area());

  // Minimized, hidden, tool and tiny windows never produce overlays.
  WindowInfo mini = target;
  mini.id = 3;
  mini.iconic = true;
  WindowInfo hidden = target;
  hidden.id = 4;
  hidden.visible = false;
  WindowInfo tool = target;
  tool.id = 5;
  tool.tool = true;
  WindowInfo tiny =
      makeWin(6, QStringLiteral("사내 메신저"), QStringLiteral("Messenger.exe"),
              Rect{0, 0, 20, 20});
  snap.windows = {mini, hidden, tool, tiny};
  CHECK(WindowTracker::evaluate(snap, cfg).isEmpty());

  // Minimized occluder above does not clip.
  snap.windows = {mini, target};
  specs = WindowTracker::evaluate(snap, cfg);
  CHECK(specs.size() == 1);
  CHECK(specs.at(0).visible == QList<Rect>{rTarget});

  // Fully covered target produces no spec.
  WindowInfo cover =
      makeWin(7, QStringLiteral("전체 화면"), QStringLiteral("cover.exe"),
              Rect{0, 0, 1920, 1080});
  snap.windows = {cover, target};
  CHECK(WindowTracker::evaluate(snap, cfg).isEmpty());

  // Bounds clamp: window hanging off-screen is clamped to the desktop.
  WindowInfo offScreen =
      makeWin(8, QStringLiteral("사내 메신저"), QStringLiteral("Messenger.exe"),
              Rect{-50, -50, 400, 300});
  snap.windows = {offScreen};
  specs = WindowTracker::evaluate(snap, cfg);
  CHECK(specs.size() == 1);
  CHECK(specs.at(0).rect == (Rect{0, 0, 350, 250}));

  // Two rules matching the same window -> exactly one spec.
  DimConfig dup = cfg;
  dup.rules = {Rule{QStringLiteral("messenger"), MatchField::Any},
               Rule{QStringLiteral("Messenger.exe"), MatchField::Process}};
  snap.windows = {target};
  specs = WindowTracker::evaluate(snap, dup);
  CHECK(specs.size() == 1);

  DimConfig titleRule;
  titleRule.rules = {Rule{QStringLiteral("사내 메신저"), MatchField::Title}};
  CHECK(WindowTracker::evaluate(snap, titleRule).size() == 1);

  runTrackerAdvanced(snap, target, cfg);
  return finishTest("sol_dim_tracker_tests");
}
