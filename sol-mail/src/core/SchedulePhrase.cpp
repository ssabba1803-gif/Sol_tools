#include "core/SchedulePhrase.h"

#include <QRegularExpression>

#include "core/SchedulePhraseHelp.h"

using phrasehelp::parseClock;
using phrasehelp::parsePeriod;
using phrasehelp::periodLabel;
using phrasehelp::folderPhrase;

namespace {

PhraseResult applyScan(const QString& hhmm, bool hasTime, AppSettings* s) {
  PhraseResult r;
  if (!hasTime) {
    r.message = QStringLiteral("정리 스캔 시각을 찾지 못했습니다.");
    return r;
  }
  s->weeklyScanTime = hhmm;
  r.changed = true;
  r.field = QStringLiteral("weeklyScanTime");
  r.value = hhmm;
  r.message =
      QStringLiteral("월요 정리 스캔 시각을 %1 (매주 월요일)로 변경합니다.")
          .arg(hhmm);
  return r;
}

PhraseResult applyBackup(const QString& period, const QString& hhmm,
                         bool hasTime, AppSettings* s) {
  PhraseResult r;
  if (!hasTime && period.isEmpty()) {
    r.message = QStringLiteral("백업 시각/주기를 찾지 못했습니다.");
    return r;
  }
  QStringList parts;
  if (!period.isEmpty()) {
    s->backupPeriod = period;
    r.field = QStringLiteral("backupPeriod");
    r.value = period;
    parts.append(periodLabel(period));
  }
  if (hasTime) {
    s->backupTime = hhmm;
    r.field = QStringLiteral("backupTime");
    r.value = hhmm;
    parts.append(hhmm);
  }
  r.changed = true;
  r.message = QStringLiteral("자동 백업 일정을 %1로 변경합니다.")
                  .arg(parts.join(QStringLiteral(" ")));
  return r;
}

}  // namespace

PhraseResult applySchedulePhrase(const QString& textIn, AppSettings* s) {
  PhraseResult r;
  const QString text = textIn.trimmed();
  if (text.isEmpty() || !s) {
    r.message = QStringLiteral("빈 명령입니다.");
    return r;
  }
  const bool scanIntent = text.contains(QStringLiteral("정리")) ||
                          text.contains(QStringLiteral("스캔"));
  const bool backupIntent =
      text.contains(QStringLiteral("백업")) && !scanIntent;
  if (!backupIntent && !scanIntent) {
    r.message = QStringLiteral(
        "일정 문장을 알아듣지 못했습니다. 예: '백업 새벽 2시로 바꿔 줘'");
    return r;
  }
  if (backupIntent && text.contains(QStringLiteral("폴더"))) {
    return folderPhrase(text, s);
  }
  QString hhmm;
  int pos = -1;
  const bool hasTime = parseClock(text, &hhmm, &pos);
  const QString period = parsePeriod(text);
  if (scanIntent) {
    return applyScan(hhmm, hasTime, s);
  }
  return applyBackup(period, hhmm, hasTime, s);
}
