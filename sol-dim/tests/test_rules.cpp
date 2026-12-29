#include "Check.h"
#include "core/PickerModel.h"
#include "core/RuleMatcher.h"

using namespace sdim;

namespace {

WindowInfo makeWindow(const QString& title, const QString& proc) {
  WindowInfo w;
  w.id = 1;
  w.title = title;
  w.process = proc;
  w.visible = true;
  w.rect = Rect{0, 0, 800, 600};
  return w;
}

}  // namespace

int main() {
  CHECK(sanitizePattern(QStringLiteral("  chrome.exe  ")) ==
        QStringLiteral("chrome.exe"));
  CHECK(sanitizePattern(QStringLiteral("a\tb\nc")) == QStringLiteral("a b c"));
  CHECK(sanitizePattern(QString(500, QLatin1Char('x'))).size() == kMaxPattern);
  CHECK(sanitizePattern(QString()).isEmpty());
  CHECK(sanitizePattern(QStringLiteral("   ")).isEmpty());
  const QString ctl = QString(QChar(1)) + QStringLiteral("ok") + QChar(7);
  CHECK(sanitizePattern(ctl) == QStringLiteral("ok"));

  const Rule any = parseRule(QStringLiteral("Chrome"));
  CHECK(any.field == MatchField::Any &&
        any.pattern == QStringLiteral("Chrome"));
  const Rule titled = parseRule(QStringLiteral("title:회사 웹"));
  CHECK(titled.field == MatchField::Title &&
        titled.pattern == QStringLiteral("회사 웹"));
  const Rule proc = parseRule(QStringLiteral("PROCESS:msedge.exe"));
  CHECK(proc.field == MatchField::Process &&
        proc.pattern == QStringLiteral("msedge.exe"));
  CHECK(!ruleValid(parseRule(QStringLiteral("   "))));
  CHECK(serializeRule(titled) == QStringLiteral("title:회사 웹"));
  CHECK(parseRule(serializeRule(proc)) == proc);

  const WindowInfo w = makeWindow(QStringLiteral("LG 그룹웨어 - Chrome"),
                                  QStringLiteral("chrome.exe"));
  CHECK(matchesRule(w, Rule{QStringLiteral("chrome"), MatchField::Title}));
  CHECK(matchesRule(w, Rule{QStringLiteral("CHROME.EXE"),
                            MatchField::Process}));
  CHECK(matchesRule(w, Rule{QStringLiteral("그룹웨어"), MatchField::Any}));
  CHECK(!matchesRule(w, Rule{QStringLiteral("그룹웨어"), MatchField::Process}));
  CHECK(!matchesRule(w, Rule{QString(), MatchField::Any}));
  CHECK(!matchesRule(w, Rule{QStringLiteral("  "), MatchField::Any}));
  CHECK(!matchesRule(w, Rule{QStringLiteral("chrome "), MatchField::Title}));

  const QList<Rule> rules{parseRule(QStringLiteral("nope")),
                          parseRule(QStringLiteral("process:chrome.exe"))};
  CHECK(matchesAny(w, rules));
  CHECK(!matchesAny(makeWindow(QStringLiteral("계산기"),
                               QStringLiteral("calc.exe")),
                    rules));

  const QList<Rule> mixed{
      Rule{QString(), MatchField::Any},
      Rule{QStringLiteral("chrome"), MatchField::Any},
      Rule{QStringLiteral("chrome"), MatchField::Any},
      Rule{QStringLiteral("bad\nrule"), MatchField::Any},
      Rule{QStringLiteral("calc"), MatchField::Process}};
  const QList<Rule> valid = validRules(mixed);
  CHECK(valid.size() == 2);
  CHECK(containsRule(valid, Rule{QStringLiteral("chrome"), MatchField::Any}));

  WindowCandidate c;
  c.title = QStringLiteral("LG 그룹웨어 - Chrome");
  c.process = QStringLiteral("chrome.exe");
  const Rule cr = candidateRule(c);
  CHECK(cr.field == MatchField::Process &&
        cr.pattern == QStringLiteral("chrome.exe"));
  WindowCandidate c2;
  c2.title = QStringLiteral("제목만");
  const Rule cr2 = candidateRule(c2);
  CHECK(cr2.field == MatchField::Title &&
        cr2.pattern == QStringLiteral("제목만"));
  CHECK(candidateMatchesRule(c, Rule{QStringLiteral("chrome.exe"),
                                     MatchField::Process}));
  CHECK(!candidateMatchesRule(c, Rule{QStringLiteral("calc.exe"),
                                      MatchField::Process}));
  CHECK(matchesRule(makeWindow(QStringLiteral("한글 창 제목입니다"),
                               QStringLiteral("Hwp.exe")),
                    parseRule(QStringLiteral("한글 창"))));

  Snapshot snap;
  snap.bounds = Rect{0, 0, 1920, 1080};
  WindowInfo a = makeWindow(QStringLiteral("사내 메신저"),
                            QStringLiteral("Messenger.exe"));
  a.id = 10;
  WindowInfo b = makeWindow(QStringLiteral("작은 창"), QStringLiteral("tiny.exe"));
  b.id = 11;
  b.rect = Rect{0, 0, 10, 10};
  WindowInfo hidden = makeWindow(QStringLiteral("숨김"), QStringLiteral("x.exe"));
  hidden.id = 12;
  hidden.visible = false;
  WindowInfo tool = makeWindow(QStringLiteral("툴팁"), QStringLiteral("x.exe"));
  tool.id = 13;
  tool.tool = true;
  snap.windows = {a, b, hidden, tool};
  DimConfig cfg;
  cfg.rules = {parseRule(QStringLiteral("process:messenger.exe"))};
  const QList<WindowCandidate> cands = buildCandidates(snap, cfg);
  CHECK(cands.size() == 1);
  CHECK(cands.at(0).targeted);
  CHECK(cands.at(0).process == QStringLiteral("Messenger.exe"));
  return finishTest("sol_dim_rules_tests");
}
