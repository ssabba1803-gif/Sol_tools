#pragma once

#include <QJsonObject>
#include <QString>
#include <QVector>

#include "core/ChatTypes.h"
#include "core/Settings.h"

namespace api {

// Presets: 0 = 초간단(slim), 1 = RTL 디버그, 2 = 문서·메일 요약, 3 = 직접 입력
QString presetName(int preset);
QString presetText(int preset);
QString effectiveSystemPrompt(const AppSettings& s);
QVector<ChatMessage> sliceHistory(const QVector<ChatMessage>& history,
                                  int maxTurns);
QJsonObject buildChatBody(const AppSettings& s,
                          const QVector<ChatMessage>& history);
QJsonObject buildBodyWithSystem(const AppSettings& s, const QString& system,
                                const QVector<ChatMessage>& messages);

}  // namespace api
