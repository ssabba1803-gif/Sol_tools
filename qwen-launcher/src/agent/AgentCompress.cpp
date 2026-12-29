#include "agent/AgentProtocol.h"

#include "core/LogExtractor.h"

namespace agentp {

namespace {

bool isUsefulLine(const QString& line) {
  if (logx::isErrorLine(line)) {
    return true;
  }
  const QString l = line.toLower();
  static const QStringList keys = {
      QStringLiteral("error"),     QStringLiteral("fail"),
      QStringLiteral("traceback"), QStringLiteral("exception"),
      QStringLiteral("cannot"),    QStringLiteral("not found"),
      QStringLiteral("denied"),    QStringLiteral("timeout"),
      QStringLiteral("fatal"),     QStringLiteral("undefined")};
  for (const QString& k : keys) {
    if (l.contains(k)) {
      return true;
    }
  }
  return false;
}

}  // namespace

QString safeLeft(const QString& s, int n) {
  if (n <= 0) {
    return QString();
  }
  if (n >= s.size()) {
    return s;
  }
  int cut = n;
  if (s.at(cut - 1).isHighSurrogate()) {
    --cut;
  }
  return s.left(cut);
}

QString compressOutput(const QString& text, int maxChars) {
  const int cap = qMax(200, maxChars);
  if (text.size() <= cap) {
    return text;
  }
  const QStringList lines = text.split(QLatin1Char('\n'));
  const int n = int(lines.size());
  const int edge = qMin(4, n);
  QString head;
  for (int i = 0; i < edge; ++i) {
    head += truncateOneLine(lines.at(i), 220) + QLatin1Char('\n');
  }
  QString tail;
  for (int i = qMax(0, n - edge); i < n; ++i) {
    tail += truncateOneLine(lines.at(i), 220) + QLatin1Char('\n');
  }
  int budget = cap - int(head.size()) - int(tail.size()) - 180;
  QString errs;
  int picked = 0;
  for (int i = edge; i < n - edge; ++i) {
    if (!isUsefulLine(lines.at(i))) {
      continue;
    }
    const QString one = QStringLiteral("L%1: %2\n")
                            .arg(i + 1)
                            .arg(truncateOneLine(lines.at(i), 220));
    if (one.size() > budget) {
      break;
    }
    errs += one;
    budget -= int(one.size());
    ++picked;
  }
  const int omitted = qMax(0, n - 2 * edge - picked);
  QString out = head;
  if (picked > 0) {
    out += QStringLiteral("[핵심 에러 %1줄 · 중간 %2줄 생략 · 전체 %3줄]\n")
               .arg(picked)
               .arg(omitted)
               .arg(n) +
           errs;
  }
  if (picked == 0) {
    out += QStringLiteral("[중간 %1줄 생략 · 전체 %2줄]\n")
               .arg(omitted)
               .arg(n);
  }
  out += QStringLiteral("--- 끝부분 ---\n") + tail;
  if (out.size() > cap) {
    return safeLeft(out, cap) + QStringLiteral("\n... (요약 한도 초과)");
  }
  return out;
}

}  // namespace agentp
