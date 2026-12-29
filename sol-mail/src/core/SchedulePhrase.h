#pragma once

#include <QString>

#include "core/AppSettings.h"

struct PhraseResult {
  bool changed = false;
  QString field;
  QString value;
  QString message;
};

// Natural-language schedule changes used by `sol-mail --apply-command` and
// the assistant ("백업 새벽 2시로 바꿔 줘", "월요일 정리 6시 30분으로").
PhraseResult applySchedulePhrase(const QString& text, AppSettings* s);
