#include "core/SchedulePhraseHelp.h"

#include <QRegularExpression>

namespace phrasehelp {

bool parseClock(const QString& text, QString* hhmm, int* matchPos) {
  if (text.contains(QStringLiteral("자정"))) {
    *hhmm = QStringLiteral("00:00");
    *matchPos = int(text.indexOf(QStringLiteral("자정")));
    return true;
  }
  int h = -1;
  int m = 0;
  int pos = -1;
  static const QRegularExpression colon(
      QStringLiteral("(\\d{1,2}):(\\d{2})"));
  const QRegularExpressionMatch cm = colon.match(text);
  if (cm.hasMatch()) {
    h = cm.captured(1).toInt();
    m = cm.captured(2).toInt();
    pos = int(cm.capturedStart());
  } else {
    static const QRegularExpression korean(
        QStringLiteral("(\\d{1,2})\\s*시(?:\\s*(\\d{1,2})\\s*분)?"));
    const QRegularExpressionMatch km = korean.match(text);
    if (!km.hasMatch()) {
      return false;
    }
    h = km.captured(1).toInt();
    m = km.captured(2).isEmpty() ? 0 : km.captured(2).toInt();
    pos = int(km.capturedStart());
  }
  const QString before = text.left(pos);
  const QString tail = before.right(4);
  if (tail.contains(QStringLiteral("오후")) ||
      tail.contains(QStringLiteral("저녁"))) {
    h = h < 12 ? h + 12 : h;
  }
  if (tail.contains(QStringLiteral("밤"))) {
    h = h == 12 ? 0 : (h < 12 ? h + 12 : h);
  }
  if (tail.contains(QStringLiteral("새벽")) && h == 12) {
    h = 0;
  }
  if ((tail.contains(QStringLiteral("오전")) ||
       tail.contains(QStringLiteral("아침"))) &&
      h == 12) {
    h = 0;
  }
  if (h < 0 || h > 23 || m < 0 || m > 59) {
    return false;
  }
  *hhmm = QStringLiteral("%1:%2")
              .arg(h, 2, 10, QLatin1Char('0'))
              .arg(m, 2, 10, QLatin1Char('0'));
  *matchPos = pos;
  return true;
}

QString parsePeriod(const QString& text) {
  if (text.contains(QStringLiteral("평일"))) {
    return QStringLiteral("weekdays");
  }
  if (text.contains(QStringLiteral("매주")) ||
      text.contains(QStringLiteral("주 1회")) ||
      text.contains(QStringLiteral("일주일"))) {
    return QStringLiteral("weekly");
  }
  if (text.contains(QStringLiteral("매일")) ||
      text.contains(QStringLiteral("날마다"))) {
    return QStringLiteral("daily");
  }
  return QString();
}

QString periodLabel(const QString& p) {
  if (p == QStringLiteral("weekdays")) {
    return QStringLiteral("평일");
  }
  if (p == QStringLiteral("weekly")) {
    return QStringLiteral("매주 월요일");
  }
  return QStringLiteral("매일");
}

PhraseResult folderPhrase(const QString& text, AppSettings* s) {
  static const QRegularExpression folderRe(
      QStringLiteral("폴더\\s*[:=]?\\s*(.+)$"));
  const QRegularExpressionMatch m = folderRe.match(text);
  PhraseResult r;
  if (!m.hasMatch()) {
    r.message = QStringLiteral("백업 폴더 경로를 찾지 못했습니다.");
    return r;
  }
  QString path = m.captured(1).trimmed();
  path.remove(QRegularExpression(
      QStringLiteral("\\s*(으로|로)?\\s*(바꿔|변경|설정|해\\s*줘|해주세요)\\s*$")));
  path.remove(QRegularExpression(QStringLiteral("\\s+(으로|로)\\s*$")));
  path = path.trimmed();
  if (path.size() >= 2 && path.startsWith(QLatin1Char('"')) &&
      path.endsWith(QLatin1Char('"'))) {
    path = path.mid(1, path.size() - 2);
  }
  if (path.isEmpty()) {
    r.message = QStringLiteral("백업 폴더 경로가 비어 있습니다.");
    return r;
  }
  s->backupDir = path;
  r.changed = true;
  r.field = QStringLiteral("backupDir");
  r.value = path;
  r.message = QStringLiteral("백업 폴더를 '%1'로 변경합니다.").arg(path);
  return r;
}

}  // namespace phrasehelp
