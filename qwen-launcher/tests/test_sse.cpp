#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>

#include "Check.h"
#include "core/PromptBuilder.h"
#include "core/Settings.h"
#include "core/SseParser.h"
#include "core/UrlBuilder.h"

static QVector<ChatMessage> makeHistory(int turns) {
  QVector<ChatMessage> h;
  for (int i = 0; i < turns; ++i) {
    h.append({QStringLiteral("user"),
              QStringLiteral("q%1").arg(i)});
    h.append({QStringLiteral("assistant"),
              QStringLiteral("a%1").arg(i)});
  }
  return h;
}

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  // SseParser: split across chunks, multiple deltas, [DONE], JSON fallback.
  SseParser p;
  QStringList deltas;
  bool done = false;
  p.feed("data: {\"choices\":[{\"delta\":{\"content\":\"Hel\"}}]}\n", deltas,
         done);
  p.feed("\ndata: {\"choices\":[{\"delta\":{\"content\":\"lo\"}}]}\r\n\r\n",
         deltas, done);
  CHECK(deltas.join(QString()) == QStringLiteral("Hello"));
  CHECK(!done);
  deltas.clear();
  p.feed("data: {\"choices\":[{\"delta\":{\"role\":\"assistant\"}}]}\n\n"
         "data: [DONE]\n\n",
         deltas, done);
  CHECK(deltas.isEmpty());
  CHECK(done);
  SseParser p2;
  deltas.clear();
  done = false;
  p2.feed("{\"choices\":[{\"message\":{\"content\":\"plain\"}}]}\n", deltas,
          done);
  CHECK(deltas.join(QString()) == QStringLiteral("plain"));
  p2.feed("garbage line\n", deltas, done);
  CHECK(deltas.size() == 1);

  // URL builder.
  CHECK(api::chatUrl(QStringLiteral("http://h:8000/v1")) ==
        QStringLiteral("http://h:8000/v1/chat/completions"));
  CHECK(api::chatUrl(QStringLiteral("http://h:8000/v1/")) ==
        QStringLiteral("http://h:8000/v1/chat/completions"));
  CHECK(api::chatUrl(QStringLiteral("http://h:8000")) ==
        QStringLiteral("http://h:8000/v1/chat/completions"));
  CHECK(api::chatUrl(QStringLiteral(
            "http://h:8000/v1/chat/completions")) ==
        QStringLiteral("http://h:8000/v1/chat/completions"));
  CHECK(api::chatUrl(QStringLiteral("  ")).isEmpty());
  CHECK(api::modelsUrl(QStringLiteral("http://h:8000/v1")) ==
        QStringLiteral("http://h:8000/v1/models"));
  CHECK(api::modelsUrl(QStringLiteral("http://h:8000")) ==
        QStringLiteral("http://h:8000/v1/models"));
  CHECK(api::modelsUrl(QStringLiteral(
            "http://h:8000/v1/chat/completions")) ==
        QStringLiteral("http://h:8000/v1/models"));

  // Prompt presets (4 presets: slim, RTL, doc/mail, custom).
  CHECK(api::presetName(0) == QStringLiteral("초간단"));
  CHECK(api::presetName(1) == QStringLiteral("RTL 디버그"));
  CHECK(api::presetName(2) == QStringLiteral("문서·메일 요약"));
  CHECK(api::presetName(3) == QStringLiteral("직접 입력"));
  CHECK(api::presetText(0).contains(QStringLiteral("very short")));
  CHECK(api::presetText(1).contains(QStringLiteral("Verilog")));
  CHECK(api::presetText(2).contains(QStringLiteral("Summarize")));
  AppSettings s;
  CHECK(api::effectiveSystemPrompt(s) == api::presetText(0));
  s.promptPreset = 2;
  CHECK(api::effectiveSystemPrompt(s) == api::presetText(2));
  s.promptPreset = 3;
  s.customPrompt = QStringLiteral("  my custom  ");
  CHECK(api::effectiveSystemPrompt(s) == QStringLiteral("my custom"));
  s.customPrompt.clear();
  CHECK(api::effectiveSystemPrompt(s) == api::presetText(0));

  // History slicing: keep only the last N user turns (+ their replies).
  const QVector<ChatMessage> hist = makeHistory(8);  // 16 messages
  const QVector<ChatMessage> kept = api::sliceHistory(hist, 3);
  CHECK(kept.size() == 6);
  CHECK(kept.first().text == QStringLiteral("q5"));
  CHECK(kept.last().text == QStringLiteral("a7"));
  CHECK(api::sliceHistory(hist, 50).size() == 16);
  CHECK(api::sliceHistory(hist, 0).isEmpty());

  // Chat body: thinking OFF default -> chat_template_kwargs.enable_thinking
  s = AppSettings();
  s.modelId = QStringLiteral("qwen-test");
  s.maxHistoryTurns = 3;
  QJsonObject body = api::buildChatBody(s, hist);
  CHECK(body.value("model").toString() == QStringLiteral("qwen-test"));
  CHECK(body.value("stream").toBool() == true);
  CHECK(body.value("max_tokens").toInt() == 4096);
  const QJsonArray msgs = body.value("messages").toArray();
  CHECK(msgs.size() == 7);  // system + 3 turns
  CHECK(msgs.at(0).toObject().value("role").toString() ==
        QStringLiteral("system"));
  CHECK(msgs.at(1).toObject().value("content").toString() ==
        QStringLiteral("q5"));
  CHECK(body.value("chat_template_kwargs").toObject()
            .value("enable_thinking").toBool(true) == false);
  s.thinking = true;
  const QJsonObject body2 = api::buildChatBody(s, hist);
  CHECK(!body2.contains(QStringLiteral("chat_template_kwargs")));

  return finishTest("sol_sse_tests");
}
