#pragma once

#include <QElapsedTimer>
#include <climits>

#include "Check.h"
#include "RedTeamUtil.h"
#include "core/RuleMatcher.h"
#include "core/WindowTracker.h"
#include "core/ZOrderClipper.h"

// Hostile rules and extreme window coordinates.
inline void redTeamRulesAndExtremes() {
  using namespace sdim;
  using namespace redteam;
  CHECK(!ruleValid(Rule{QString(200000, QLatin1Char('a')), MatchField::Any}));
  CHECK(!ruleValid(Rule{QString(QChar(0)) + QStringLiteral("x"),
                        MatchField::Any}));
  const Rule regexish = parseRule(QStringLiteral(".*"));
  WindowInfo plain;
  plain.title = QStringLiteral("hello world");
  plain.process = QStringLiteral("a.exe");
  plain.id = 1;
  plain.visible = true;
  CHECK(!matchesRule(plain, regexish));
  CHECK(!matchesRule(plain, parseRule(QStringLiteral(".*"))));
  CHECK(matchesRule(plain, parseRule(QStringLiteral("o w"))));
  CHECK(!matchesRule(plain, Rule{QStringLiteral("hello\tworld"),
                                 MatchField::Any}));
  CHECK(sanitizePattern(QString(QChar(0xD800)) + QStringLiteral("x")).size() <=
        2);
  CHECK(parseRule(QStringLiteral("title:")).pattern.isEmpty());
  CHECK(!ruleValid(parseRule(QStringLiteral("title:"))));

  Snapshot extreme;
  extreme.bounds = Rect{0, 0, 1920, 1080};
  const int vals[] = {INT_MIN, INT_MAX, 0, -1, kMaxCoord, -kMaxCoord};
  quintptr id = 1;
  for (int vx : vals) {
    for (int vy : vals) {
      WindowInfo w;
      w.id = id++;
      w.title = QStringLiteral("Messenger");
      w.process = QStringLiteral("msgr.exe");
      w.rect = Rect{vx, vy, vx < 0 ? 400 : vx % 5000, 300};
      w.visible = true;
      extreme.windows.append(w);
    }
  }
  DimConfig cfg;
  cfg.rules = {Rule{QStringLiteral("msgr.exe"), MatchField::Process}};
  const QList<OverlaySpec> extSpecs = WindowTracker::evaluate(extreme, cfg);
  for (const OverlaySpec& s : extSpecs) {
    CHECK(insideAll(s.visible, s.rect));
    CHECK(disjointAll(s.visible));
    CHECK(sumArea(s.visible) <= s.rect.area());
  }
  CHECK(extreme.windows.size() == 36);

  Snapshot neg;
  WindowInfo bad;
  bad.id = 50;
  bad.title = QStringLiteral("Messenger");
  bad.visible = true;
  bad.rect = Rect{100, 100, -500, -400};
  WindowInfo ok;
  ok.id = 51;
  ok.title = QStringLiteral("Messenger");
  ok.process = QStringLiteral("msgr.exe");
  ok.visible = true;
  ok.rect = Rect{-100, -100, 300, 300};
  neg.windows = {bad, ok};
  const QList<OverlaySpec> negSpecs = WindowTracker::evaluate(neg, cfg);
  CHECK(negSpecs.size() == 1);
  CHECK(negSpecs.at(0).windowId == 51);
  CHECK(negSpecs.at(0).rect == (Rect{-100, -100, 300, 300}));
}

// Occluder cap, randomized clipping invariants, exact geometry coverage.
inline void redTeamOccludersAndFuzz() {
  using namespace sdim;
  using namespace redteam;
  DimConfig cfg;
  cfg.rules = {Rule{QStringLiteral("msgr.exe"), MatchField::Process}};
  Snapshot many;
  many.bounds = Rect{0, 0, 1920, 1080};
  WindowInfo cover;
  cover.id = 1;
  cover.title = QStringLiteral("전체화면");
  cover.visible = true;
  cover.rect = Rect{0, 0, 1920, 1080};
  many.windows.append(cover);
  for (int i = 0; i < 500; ++i) {
    WindowInfo o;
    o.id = quintptr(100 + i);
    o.title = QStringLiteral("o%1").arg(i);
    o.visible = true;
    o.rect = Rect{0, 0, 1920, 10};
    many.windows.append(o);
  }
  WindowInfo victim;
  victim.id = 2;
  victim.title = QStringLiteral("Messenger");
  victim.process = QStringLiteral("msgr.exe");
  victim.visible = true;
  victim.rect = Rect{100, 100, 600, 400};
  many.windows.append(victim);
  CHECK(WindowTracker::evaluate(many, cfg).isEmpty());

  std::mt19937 rng(20261230u);
  QElapsedTimer timer;
  timer.start();
  for (int iter = 0; iter < 40; ++iter) {
    Snapshot snap;
    snap.bounds = Rect{0, 0, 1600, 900};
    const int n = 5 + int(rng() % 30);
    for (int i = 0; i < n; ++i) {
      const Rect r = randomRect(rng, -100, 1500, 700);
      snap.windows.append(randomWindow(quintptr(i + 1), r));
    }
    DimConfig rc;
    rc.rules = {Rule{QStringLiteral("proc0.exe"), MatchField::Process},
                Rule{QStringLiteral("창 1"), MatchField::Any},
                Rule{QStringLiteral("proc3"), MatchField::Process}};
    const QList<OverlaySpec> specs = WindowTracker::evaluate(snap, rc);
    for (const OverlaySpec& s : specs) {
      CHECK(insideAll(s.visible, s.rect));
      CHECK(disjointAll(s.visible));
      CHECK(sumArea(s.visible) <= s.rect.area());
      CHECK(s.rect.x >= 0 && s.rect.y >= 0 && s.rect.right() <= 1600 &&
            s.rect.bottom() <= 900);
    }
  }
  CHECK(timer.elapsed() < 5000);

  const Rect tgt{0, 0, 400, 400};
  const QList<Rect> occ{Rect{50, 50, 100, 100}, Rect{150, 60, 200, 280},
                        Rect{-20, 300, 250, 60}, Rect{390, 0, 50, 50}};
  const QList<Rect> vis = visibleRegion(tgt, occ);
  CHECK(insideAll(vis, tgt));
  CHECK(disjointAll(vis));
  for (int y = 0; y < 400; y += 7) {
    for (int x = 0; x < 400; x += 7) {
      CHECK(hit(vis, x, y) != hit(occ, x, y));
    }
  }
}
