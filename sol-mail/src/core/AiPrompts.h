#pragma once

#include <QString>

#include "core/MailTypes.h"

namespace aiprompts {

QString classifySystem();
QString classifyUser(const MailDetail& detail);
QString excerptForAi(const MailDetail& detail, int maxChars = 1400);
QString searchSystem();
QString chatSystem();
QString searchUser(const QString& question, qint64 nowMs);
// v1.5 main-window AI chat: context-aware reply + optional JSON action.
QString chatAssistSystem();
QString chatAssistUser(const QString& context, const QString& history,
                       const QString& question);

}  // namespace aiprompts
