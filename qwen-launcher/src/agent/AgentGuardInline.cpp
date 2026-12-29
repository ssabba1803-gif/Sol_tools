#include "agent/AgentGuard.h"

#include <QRegularExpression>

namespace guard {
namespace detail {

namespace {

bool hasInlineCodeFlag(const QString& prog, const QStringList& args) {
  const bool python = prog.startsWith(QLatin1String("python")) ||
                      prog == QLatin1String("py") ||
                      prog.startsWith(QLatin1String("pypy"));
  const bool node = prog == QLatin1String("node") ||
                    prog == QLatin1String("nodejs") ||
                    prog == QLatin1String("deno") ||
                    prog == QLatin1String("bun");
  const bool other = prog.startsWith(QLatin1String("perl")) ||
                     prog == QLatin1String("ruby") ||
                     prog == QLatin1String("php") ||
                     prog == QLatin1String("lua") ||
                     prog == QLatin1String("tclsh");
  if (!python && !node && !other) return false;
  for (const QString& raw : args) {
    const QString a = raw.toLower();
    if (!a.startsWith('-')) continue;
    const bool shortFlag = !a.startsWith(QLatin1String("--"));
    if (python && shortFlag && a.contains(QLatin1Char('c'))) return true;
    if (node && (a == QLatin1String("-e") || a == QLatin1String("--eval") ||
                 a == QLatin1String("-p") || a == QLatin1String("--print"))) {
      return true;
    }
    if (other && shortFlag &&
        (a.contains(QLatin1Char('e')) || a.contains(QLatin1Char('r')))) {
      return true;
    }
  }
  return false;
}

bool sedInPlace(const QStringList& args) {
  for (const QString& raw : args) {
    const QString a = raw.toLower();
    if (a == QLatin1String("--in-place")) return true;
    const bool shortFlag = a.size() > 1 && a.startsWith('-') &&
                           !a.startsWith(QLatin1String("--"));
    if (shortFlag && a.contains(QLatin1Char('i'))) return true;
  }
  return false;
}

}  // namespace

namespace {

bool hitWith(QString* reason, const QString& why) {
  if (reason) *reason = why;
  return true;
}

}  // namespace

bool autoModeInlineBlocked(const QStringList& eff, QString* reason) {
  if (eff.isEmpty()) return false;
  const QString prog = programName(eff.first());
  if (prog == QLatin1String("sed") && sedInPlace(eff.mid(1))) {
    return hitWith(reason, QStringLiteral(
        "자동 실행 모드에서는 원본 덮어쓰기(sed -i)가 차단됩니다 — "
        "확인 모드로 되돌리거나 edit_file을 쓰세요."));
  }
  if (!hasInlineCodeFlag(prog, eff.mid(1))) return false;
  return hitWith(reason, QStringLiteral(
      "자동 실행 모드에서는 인터프리터 인라인 코드(-c/-e, %1) 실행이 "
      "차단됩니다 — 스크립트 파일을 쓰거나 확인 모드로 되돌리세요.")
      .arg(prog));
}

bool extendedShellPatterns(const QString& lower, QString* reason) {
  auto hit = [reason](const QString& why) {
    if (reason) *reason = why;
    return true;
  };
  static const QRegularExpression findDel(QStringLiteral(
      R"((?:^|[;&|]\s*|\s)find\s+[^;&|]*-delete(?:\s|$|[;&|]))"));
  if (findDel.match(lower).hasMatch()) {
    return hit(QStringLiteral("find -delete 삭제는 차단됩니다."));
  }
  static const QRegularExpression gitClean(QStringLiteral(
      R"((?:^|[;&|]\s*|\s)git\s+(?:-[cC]\s+\S+\s+)*clean(?:\s|$|[;&|]))"));
  if (gitClean.match(lower).hasMatch()) {
    return hit(QStringLiteral("git clean 삭제는 차단됩니다."));
  }
  static const QRegularExpression xargsRm(
      QStringLiteral(R"((?:^|[;&|]\s*|\s)xargs\b[^;&|]*\brm\b)"));
  if (xargsRm.match(lower).hasMatch()) {
    return hit(QStringLiteral("xargs rm 삭제는 차단됩니다."));
  }
  static const QRegularExpression rdCompact(
      QStringLiteral(R"((?:^|[;&|]\s*|\s)(?:rd|rmdir)\s+[^;&|]*/s[^;&|]*/q)"));
  if (rdCompact.match(lower).hasMatch()) {
    return hit(QStringLiteral("강제 폴더/파일 삭제(/s /q)는 차단됩니다."));
  }
  static const QRegularExpression rmAbs(QStringLiteral(
      R"((?:^|[;&|]\s*|\s)rm\s+-[a-z]*r[a-z]*\s+["']?(?:/|[a-z]:[\\/]))"));
  if (rmAbs.match(lower).hasMatch()) {
    return hit(QStringLiteral("절대 경로 재귀 삭제(rm -r /...)는 차단됩니다."));
  }
  return false;
}

}  // namespace detail
}  // namespace guard
