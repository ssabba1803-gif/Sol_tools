#include "core/Settings.h"

#include <QFile>
#include <QSettings>

namespace {

template <typename T>
T readValue(QSettings& s, const QString& key, const T& fallback) {
  const QVariant v = s.value(key);
  if (!v.isValid()) {
    return fallback;
  }
  return v.value<T>();
}

int clampInt(int v, int lo, int hi) {
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

double clampDouble(double v, double lo, double hi) {
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

}  // namespace

AppSettings AppSettings::load(const QString& file) {
  AppSettings a;
  QSettings s(file, QSettings::IniFormat);
  a.baseUrl = readValue<QString>(s, "model/baseUrl", a.baseUrl).trimmed();
  a.apiKey = readValue<QString>(s, "model/apiKey", a.apiKey);
  a.modelId = readValue<QString>(s, "model/modelId", a.modelId).trimmed();
  a.thinking = readValue<bool>(s, "model/thinking", a.thinking);
  a.maxTokens = clampInt(
      readValue<int>(s, "model/maxTokens", a.maxTokens), 1, 131072);
  a.temperature = clampDouble(
      readValue<double>(s, "model/temperature", a.temperature), 0.0, 2.0);
  a.quietNotify = readValue<bool>(s, "notify/quiet", a.quietNotify);
  a.toastPopup = readValue<bool>(s, "notify/toast", a.toastPopup);
  a.sshHost = readValue<QString>(s, "ssh/host", a.sshHost).trimmed();
  a.pathMap = readValue<QString>(s, "ssh/pathMap", a.pathMap).trimmed();
  a.promptPreset = clampInt(
      readValue<int>(s, "prompt/preset", a.promptPreset), 0, 3);
  a.customPrompt = readValue<QString>(s, "prompt/custom", a.customPrompt);
  a.maxHistoryTurns = clampInt(
      readValue<int>(s, "prompt/maxHistoryTurns", a.maxHistoryTurns), 1, 100);
  a.fontPx = clampInt(readValue<int>(s, "view/fontPx", a.fontPx), 9, 24);
  a.autoMode = readValue<bool>(s, "agent/autoMode", a.autoMode);
  a.maxAutoSteps = clampInt(
      readValue<int>(s, "agent/maxSteps", a.maxAutoSteps), 1, 32);
  a.workDir = readValue<QString>(s, "agent/workDir", a.workDir).trimmed();
  a.bypassProxy =
      readValue<bool>(s, "net/bypassProxy", a.bypassProxy);
  a.allowSelfSigned =
      readValue<bool>(s, "net/allowSelfSigned", a.allowSelfSigned);
  if (a.modelId.isEmpty()) {
    a.modelId = QStringLiteral("qwen3-coder-30b-instruct");
  }
  return a;
}

void AppSettings::save(const QString& file) const {
  QSettings s(file, QSettings::IniFormat);
  s.setValue("model/baseUrl", baseUrl.trimmed());
  s.setValue("model/apiKey", apiKey);
  s.setValue("model/modelId", modelId.trimmed());
  s.setValue("model/thinking", thinking);
  s.setValue("model/maxTokens", clampInt(maxTokens, 1, 131072));
  s.setValue("model/temperature", clampDouble(temperature, 0.0, 2.0));
  s.setValue("notify/quiet", quietNotify);
  s.setValue("notify/toast", toastPopup);
  s.setValue("ssh/host", sshHost.trimmed());
  s.setValue("ssh/pathMap", pathMap.trimmed());
  s.setValue("prompt/preset", clampInt(promptPreset, 0, 3));
  s.setValue("prompt/custom", customPrompt);
  s.setValue("prompt/maxHistoryTurns", clampInt(maxHistoryTurns, 1, 100));
  s.setValue("view/fontPx", clampInt(fontPx, 9, 24));
  s.setValue("agent/autoMode", autoMode);
  s.setValue("agent/maxSteps", clampInt(maxAutoSteps, 1, 32));
  s.setValue("agent/workDir", workDir.trimmed());
  s.setValue("net/bypassProxy", bypassProxy);
  s.setValue("net/allowSelfSigned", allowSelfSigned);
  s.sync();
#ifdef Q_OS_UNIX
  // The INI can hold the API key: keep it owner-only (0600).
  QFile::setPermissions(file, QFileDevice::ReadOwner |
                                  QFileDevice::WriteOwner);
#endif
}
