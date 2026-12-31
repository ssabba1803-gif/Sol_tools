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

}  // namespace aiprompts
