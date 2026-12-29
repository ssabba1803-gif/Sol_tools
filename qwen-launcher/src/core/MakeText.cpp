#include "core/MakeText.h"

#include <QRegularExpression>
#include <QStringList>

namespace cmd::detail {

bool isStopWord(const QString& w) {
  static const QStringList stop = {
      QStringLiteral("a"), QStringLiteral("an"), QStringLiteral("the"),
      QStringLiteral("it"), QStringLiteral("this"), QStringLiteral("that"),
      QStringLiteral("me"), QStringLiteral("you"), QStringLiteral("sure"),
      QStringLiteral("sense"), QStringLiteral("again"), QStringLiteral("new"),
      QStringLiteral("good"), QStringLiteral("great"), QStringLiteral("better"),
      QStringLiteral("possible"), QStringLiteral("clear"),
      QStringLiteral("easy"), QStringLiteral("fast"),
      QStringLiteral("short"), QStringLiteral("long"),
      QStringLiteral("list"), QStringLiteral("table"),
      QStringLiteral("plan"), QStringLiteral("summary"),
      QStringLiteral("file"), QStringLiteral("files"),
      QStringLiteral("code"), QStringLiteral("function"),
      QStringLiteral("script"), QStringLiteral("program"),
      QStringLiteral("change"), QStringLiteral("to"),
      QStringLiteral("of"), QStringLiteral("with"), QStringLiteral("for"),
      QStringLiteral("from"), QStringLiteral("in"), QStringLiteral("on")};
  return w.isEmpty() ? false : stop.contains(w.toLower());
}

bool hasHangul(const QString& s) {
  for (const QChar c : s) {
    const ushort u = c.unicode();
    if (u >= 0x1100 && u <= 0x11FF) {
      return true;
    }
    if (u >= 0x3130 && u <= 0x318F) {
      return true;
    }
    if (u >= 0xAC00 && u <= 0xD7A3) {
      return true;
    }
  }
  return false;
}

bool hasMakeToken(const QString& s) {
  static const QRegularExpression re(QStringLiteral(
      R"((?:^|[^A-Za-z0-9_])make(?![A-Za-z0-9_]))"));
  return re.match(s).hasMatch();
}

bool hasExecIntent(const QString& s) {
  static const QRegularExpression re(QStringLiteral(
      "(다시|돌려|돌리|실행|빌드|컴파일|구동|해줘|해라|하자|해주세요|"
      "실행해|해\\s*달)"));
  return re.match(s).hasMatch();
}

bool hasPathToken(const QString& s) {
  static const QRegularExpression win(QStringLiteral(R"([A-Za-z]:[\\/])"));
  static const QRegularExpression posix(QStringLiteral(
      R"((?:^|\s)/(?:home|workspace|mnt|opt|data|tmp|work|proj|root|)"
      R"(srv|var)/)"));
  static const QRegularExpression unc(QStringLiteral(R"(\\\\[^\\\s]+\\)"));
  return win.match(s).hasMatch() || posix.match(s).hasMatch() ||
         unc.match(s).hasMatch();
}

bool hasExplicitCommand(const QString& s) {
  static const QRegularExpression runRe(
      QStringLiteral(
          R"(\b(run|rerun|re-run|execute|invoke|do)\s+(the\s+)?make\b)"),
      QRegularExpression::CaseInsensitiveOption);
  static const QRegularExpression shellRe(QStringLiteral(
      R"([;&|`$>]\s*make(?:\s|$))"));
  return runRe.match(s).hasMatch() || shellRe.match(s).hasMatch();
}

bool bareMake(const QString& s) {
  static const QRegularExpression re(QStringLiteral(
      R"(^make(?:\s+([A-Za-z0-9_.-]+))?\s*[.!?]*$)"));
  const QRegularExpressionMatch m = re.match(s.trimmed());
  if (!m.hasMatch()) {
    return false;
  }
  return !isStopWord(m.captured(1));
}

bool makeIsVerb(const QString& s) {
  static const QRegularExpression re(QStringLiteral(
      R"((?:^|[^A-Za-z0-9_])make\b(?:\s+([A-Za-z0-9_.-]+))?)"));
  const QRegularExpressionMatch m = re.match(s);
  if (!m.hasMatch()) {
    return true;
  }
  return isStopWord(m.captured(1));
}

bool validTarget(const QString& t) {
  if (t.isEmpty() || t.startsWith(QLatin1Char('-'))) {
    return false;
  }
  return !isStopWord(t);
}

}  // namespace cmd::detail
