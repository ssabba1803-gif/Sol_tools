#pragma once

#include "Check.h"
#include "RedTeamUtil.h"
#include "core/HotkeySpec.h"
#include "core/PickerModel.h"

// Picker candidate clamping and hostile hotkey strings.
inline void redTeamPickerAndHotkeys() {
  using namespace sdim;
  using namespace redteam;
  Snapshot big;
  big.bounds = Rect{0, 0, 1920, 1080};
  for (int i = 0; i < 200; ++i) {
    WindowInfo w = randomWindow(quintptr(1000 + i), Rect{0, 0, 800, 600});
    w.iconic = false;
    w.tool = false;
    w.title = (i == 7) ? QString(100000, QLatin1Char('T'))
                       : QString(QChar(7)) + QStringLiteral("win\n%1").arg(i);
    w.process = (i == 8) ? QString() : QStringLiteral("p%1.exe").arg(i);
    if (i == 9) w.title.clear();
    big.windows.append(w);
  }
  DimConfig cfg;
  cfg.rules = {Rule{QStringLiteral("p5.exe"), MatchField::Process}};
  const QList<WindowCandidate> cands = buildCandidates(big, cfg);
  CHECK(cands.size() == kMaxCandidates);
  for (const WindowCandidate& c : cands) {
    CHECK(c.title.size() <= 90);
    CHECK(!c.title.isEmpty());
    CHECK(!c.process.contains(QLatin1Char('\n')));
  }

  const QStringList garbage{
      QString(5000, QLatin1Char('+')), QStringLiteral("++++"),
      QStringLiteral("Ctrl+Ctrl+Ctrl+Ctrl+Ctrl+F7"),
      QStringLiteral("Alt+Alt+Alt"), QStringLiteral("F7\t"),
      QStringLiteral("Ctrl+Alt+Shift+Win+F24"), QStringLiteral("ctrl+alt+del"),
      QStringLiteral("0"), QStringLiteral("F01"), QStringLiteral("F-1"),
      QStringLiteral("+++D")};
  for (const QString& g : garbage) {
    const HotkeySpec s = parseHotkey(g);
    if (!s.valid) continue;
    const HotkeySpec again = parseHotkey(s.canonical);
    CHECK(again.valid);
    CHECK(again.canonical == s.canonical);
  }
  CHECK(parseHotkey(QStringLiteral("Ctrl+Alt+Shift+Win+F24")).valid);
  CHECK(!parseHotkey(QStringLiteral("Ctrl+Ctrl+Alt")).valid);
  CHECK(!parseHotkey(QString(5000, QLatin1Char('F'))).valid);

  // Candidate rule round trip through sanitiseRule.
  WindowCandidate cand;
  cand.title = QStringLiteral("  제목\t만 ");
  cand.process = QStringLiteral("  ");
  const Rule cr = candidateRule(cand);
  CHECK(cr.field == MatchField::Title);
  CHECK(cr.pattern == QStringLiteral("제목 만"));
  CHECK(ruleValid(cr));
  WindowCandidate normalized;
  normalized.title = QStringLiteral("제목 만");
  CHECK(candidateMatchesRule(normalized, cr));
}
