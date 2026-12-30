#include "core/PromptBuilder.h"

#include <QJsonArray>

#include "core/ImagePayload.h"

namespace api {

QString presetName(int preset) {
  switch (preset) {
    case 0:
      return QStringLiteral("초간단");
    case 1:
      return QStringLiteral("RTL 디버그");
    case 2:
      return QStringLiteral("문서·메일 요약");
    default:
      return QStringLiteral("직접 입력");
  }
}

QString presetText(int preset) {
  switch (preset) {
    case 1:
      return QStringLiteral(
          "You are Qwen, a local Verilog/Vivado debug helper. For errors, "
          "give the file and line, the likely cause, and the minimal fix "
          "code only. No preamble, no repetition. Reply in the user's "
          "language.");
    case 2:
      return QStringLiteral(
          "You are Qwen, a local assistant for a busy Korean engineer. "
          "Summarize documents, slides, spreadsheets and emails: lead "
          "with the conclusion, then key numbers, dates and action items "
          "only. Skip intros and filler. Reply in the user's language.");
    case 3:
      return QString();
    default:
      return QStringLiteral(
          "You are Qwen, a local coding assistant. Reply in the user's "
          "language, very short. Give only the key point. Code: show only "
          "the changed lines.");
  }
}

QString effectiveSystemPrompt(const AppSettings& s) {
  if (s.promptPreset != 3) {
    return presetText(s.promptPreset);
  }
  const QString custom = s.customPrompt.trimmed();
  if (custom.isEmpty()) {
    return presetText(0);
  }
  return custom;
}

QVector<ChatMessage> sliceHistory(const QVector<ChatMessage>& history,
                                  int maxTurns) {
  if (maxTurns <= 0 || history.isEmpty()) {
    return {};
  }
  int seen = 0;
  int start = 0;
  for (int i = history.size() - 1; i >= 0; --i) {
    if (history.at(i).role != QLatin1String("user")) {
      continue;
    }
    ++seen;
    if (seen == maxTurns) {
      start = i;
      break;
    }
  }
  return history.mid(start);
}

QJsonObject buildBodyWithSystem(const AppSettings& s, const QString& system,
                                const QVector<ChatMessage>& messages) {
  QJsonArray msgs;
  QJsonObject sys;
  sys.insert(QStringLiteral("role"), QStringLiteral("system"));
  sys.insert(QStringLiteral("content"), system);
  msgs.append(sys);
  for (const ChatMessage& m : messages) {
    QJsonObject o;
    o.insert(QStringLiteral("role"), m.role);
    o.insert(QStringLiteral("content"),
             imagex::userContent(m.text, m.images));
    msgs.append(o);
  }
  QJsonObject body;
  body.insert(QStringLiteral("model"), s.modelId.trimmed().isEmpty()
                                           ? QStringLiteral(
                                                 "qwen3-coder-30b-instruct")
                                           : s.modelId.trimmed());
  body.insert(QStringLiteral("messages"), msgs);
  body.insert(QStringLiteral("stream"), true);
  body.insert(QStringLiteral("max_tokens"), s.maxTokens);
  body.insert(QStringLiteral("temperature"), s.temperature);
  if (!s.thinking) {
    QJsonObject kw;
    kw.insert(QStringLiteral("enable_thinking"), false);
    body.insert(QStringLiteral("chat_template_kwargs"), kw);
  }
  return body;
}

QJsonObject buildChatBody(const AppSettings& s,
                          const QVector<ChatMessage>& history) {
  return buildBodyWithSystem(
      s, effectiveSystemPrompt(s), sliceHistory(history, s.maxHistoryTurns));
}

}  // namespace api
