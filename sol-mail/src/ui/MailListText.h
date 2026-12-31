#pragma once

#include <QString>

#include "core/MailTypes.h"

// Row text for the mail list: sender/summary lines and the date+time stamp.
namespace listtext {

QString timeText(qint64 sentAt);
QString senderText(const MailRow& r);
QString summaryText(const MailRow& r);

}  // namespace listtext
