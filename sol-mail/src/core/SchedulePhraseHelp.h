#pragma once

#include <QString>

#include "core/SchedulePhrase.h"

namespace phrasehelp {

bool parseClock(const QString& text, QString* hhmm, int* matchPos);
QString parsePeriod(const QString& text);
QString periodLabel(const QString& period);
PhraseResult folderPhrase(const QString& text, AppSettings* s);

}  // namespace phrasehelp
