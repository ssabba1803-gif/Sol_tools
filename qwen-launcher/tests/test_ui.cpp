#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "Check.h"
#include "core/CodeHighlight.h"
#include "core/InlineMarkdown.h"
#include "core/MarkdownBlocks.h"
#include "core/NotifyPolicy.h"
#include "core/PromptBuilder.h"
#include "core/Settings.h"
#include "ui/AssistantBubble.h"
#include "ui/SettingsDrawer.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);

  // Presentation-safe notify policy (defaults: quiet ON, toast OFF).
  NotifyAction a = notify::decide(true, false, false, true);
  CHECK(a.badge && a.flash && !a.toast);
  a = notify::decide(true, true, false, true);
  CHECK(a.badge && a.flash && a.toast);
  a = notify::decide(false, true, false, true);
  CHECK(!a.badge && !a.flash && a.toast);
  a = notify::decide(true, true, true, true);  // window active -> none
  CHECK(!a.badge && !a.flash && !a.toast);
  a = notify::decide(true, true, false, false);  // failed/aborted -> none
  CHECK(!a.badge && !a.flash && !a.toast);
  a = notify::decide(false, false, false, true);
  CHECK(!a.badge && !a.flash && !a.toast);

  // Markdown block splitting.
  const QVector<MdBlock> blocks = md::splitBlocks(QStringLiteral(
      "intro line\n```verilog\nreg a;\n```\nend line"));
  CHECK(blocks.size() == 3);
  CHECK(!blocks.at(0).code);
  CHECK(blocks.at(0).text == QStringLiteral("intro line"));
  CHECK(blocks.at(1).code && blocks.at(1).lang == QStringLiteral("verilog"));
  CHECK(blocks.at(1).text == QStringLiteral("reg a;"));
  CHECK(!blocks.at(2).code && blocks.at(2).text == QStringLiteral("end line"));
  const QVector<MdBlock> open = md::splitBlocks(QStringLiteral(
      "```\ncode only"));
  CHECK(open.size() == 1 && open.at(0).code);
  CHECK(md::splitBlocks(QString()).isEmpty());

  // Syntax colors + HTML escaping.
  const QString h = md::highlightCode(
      QStringLiteral("if (a <= b) begin // note\nx = 1; \"s\""), "verilog");
  CHECK(h.contains(QStringLiteral("#C792EA")));  // keyword
  CHECK(h.contains(QStringLiteral("#636775")));  // comment gray
  CHECK(h.contains(QStringLiteral("#C3E88D")));  // string
  CHECK(h.contains(QStringLiteral("#F78C6C")));  // number
  CHECK(h.contains(QStringLiteral("&lt;=")));
  CHECK(!h.contains(QStringLiteral("a <= b")));
  // Inline markdown.
  const QString inl = md::inlineHtml(QStringLiteral("**bold** `x`"));
  CHECK(inl.contains(QStringLiteral("<b>bold</b>")));
  CHECK(inl.contains(QStringLiteral("monospace")));

  // Settings drawer: 4 presets apply / collect / save roundtrip.
  SettingsDrawer d;
  AppSettings s;
  d.load(s);
  CHECK(d.collect().promptPreset == 0);
  CHECK(d.collect().customPrompt.isEmpty());
  CHECK(d.collect().quietNotify == true);
  CHECK(d.collect().toastPopup == false);
  CHECK(d.collect().autoMode == false);
  CHECK(d.collect().maxAutoSteps == 8);
  CHECK(d.collect().workDir.isEmpty());
  s.promptPreset = 2;  // 문서·메일 요약
  d.load(s);
  CHECK(d.collect().promptPreset == 2);
  CHECK(d.collect().customPrompt.isEmpty());
  s.promptPreset = 3;
  s.customPrompt = QStringLiteral("custom harness line");
  s.maxHistoryTurns = 4;
  s.autoMode = true;
  s.maxAutoSteps = 16;
  s.workDir = QStringLiteral("/tmp/work");
  d.load(s);
  AppSettings got = d.collect();
  CHECK(got.promptPreset == 3);
  CHECK(got.customPrompt == QStringLiteral("custom harness line"));
  CHECK(got.maxHistoryTurns == 4);
  CHECK(got.quietNotify && !got.toastPopup);
  CHECK(got.autoMode && got.maxAutoSteps == 16);
  CHECK(got.workDir == QStringLiteral("/tmp/work"));
  QTemporaryDir tmp;
  const QString ini = tmp.path() + "/s.ini";
  got.save(ini);
  const AppSettings back = AppSettings::load(ini);
  CHECK(back.promptPreset == 3);
  CHECK(back.customPrompt == QStringLiteral("custom harness line"));
  CHECK(back.maxHistoryTurns == 4);

  // Inline 2-step "delete all conversations" confirmation.
  d.setConversations(
      {{QStringLiteral("id1"), QStringLiteral("t1"),
        QDateTime::currentDateTime()}},
      QStringLiteral("id1"));
  QPushButton* delAll = nullptr;
  QPushButton* delOne = nullptr;
  for (QPushButton* b : d.findChildren<QPushButton*>()) {
    if (b->text() == QStringLiteral("전체 대화 삭제")) {
      delAll = b;
    }
    if (b->text() == QStringLiteral("삭제")) {
      delOne = b;
    }
  }
  CHECK(delAll != nullptr);
  CHECK(delOne != nullptr);
  QSignalSpy allSpy(&d, &SettingsDrawer::deleteAllRequested);
  QSignalSpy oneSpy(&d, &SettingsDrawer::conversationDeleteRequested);
  delAll->click();
  CHECK(allSpy.count() == 0);
  CHECK(delAll->text().contains(QStringLiteral("한 번 더")));
  delAll->click();
  CHECK(allSpy.count() == 1);
  delOne->click();
  CHECK(oneSpy.count() == 1);
  CHECK(oneSpy.takeFirst().at(0).toString() == QStringLiteral("id1"));
  d.setConversations({}, {});
  CHECK(!delAll->isEnabled());

  // AssistantBubble: streaming updates only touch the last text label.
  AssistantBubble bubble;
  bubble.show();
  bubble.appendText(QStringLiteral("first line"));
  CHECK(waitUntil([&]() { return bubble.lastTextLabel() != nullptr; }, 3000));
  QLabel* label = bubble.lastTextLabel();
  CHECK(label != nullptr && label->text().contains(QStringLiteral("first")));
  bubble.appendText(QStringLiteral(" extended"));
  CHECK(waitUntil([&]() {
    return label != nullptr &&
           label->text().contains(QStringLiteral("extended"));
  }, 3000));
  CHECK(bubble.lastTextLabel() == label);
  bubble.finalize(false, false);
  CHECK(bubble.isFinished() && bubble.text().endsWith("extended"));

  return finishTest("qwen_ui_tests");
}
