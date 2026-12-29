#pragma once

#include "Check.h"
#include "core/DimColor.h"
#include "core/RuleMatcher.h"
#include "core/WindowTracker.h"

// Stateful change detection: move / resize / minimize / close / color change.
inline void runTrackerAdvanced(sdim::Snapshot snap,
                               const sdim::WindowInfo& target,
                               const sdim::DimConfig& cfg) {
  using namespace sdim;
  WindowTracker tracker;
  snap.windows = {target};
  tracker.compute(snap, cfg);
  CHECK(tracker.changed());
  CHECK(tracker.last().size() == 1);
  tracker.compute(snap, cfg);
  CHECK(!tracker.changed());

  WindowInfo moved = target;
  moved.rect = Rect{120, 100, 800, 600};
  snap.windows = {moved};
  const QList<OverlaySpec> movedSpecs = tracker.compute(snap, cfg);
  CHECK(tracker.changed());
  CHECK(movedSpecs.at(0).rect.x == 120);

  WindowInfo resized = moved;
  resized.rect = Rect{120, 100, 900, 600};
  snap.windows = {resized};
  tracker.compute(snap, cfg);
  CHECK(tracker.changed());
  CHECK(tracker.last().at(0).rect.w == 900);

  WindowInfo minimized = resized;
  minimized.iconic = true;
  snap.windows = {minimized};
  const QList<OverlaySpec> none = tracker.compute(snap, cfg);
  CHECK(tracker.changed());
  CHECK(none.isEmpty());

  snap.windows = {resized};
  tracker.compute(snap, cfg);
  CHECK(tracker.changed());
  snap.windows = {};
  const QList<OverlaySpec> closed = tracker.compute(snap, cfg);
  CHECK(tracker.changed());
  CHECK(closed.isEmpty());

  snap.windows = {target};
  tracker.compute(snap, cfg);
  DimConfig brighter = cfg;
  brighter.darkness = 60;
  tracker.compute(snap, brighter);
  CHECK(tracker.changed());
  const Rgba bright = overlayColor(60, ColorPreset::Neutral);
  CHECK(tracker.last().at(0).color == bright);
  brighter.preset = ColorPreset::Amber;
  tracker.compute(snap, brighter);
  CHECK(tracker.changed());
  CHECK(tracker.last().at(0).color == overlayColor(60, ColorPreset::Amber));

  DimConfig toggledOff = brighter;
  toggledOff.enabled = false;
  const QList<OverlaySpec> cleared = tracker.compute(snap, toggledOff);
  CHECK(tracker.changed());
  CHECK(cleared.isEmpty());
}
