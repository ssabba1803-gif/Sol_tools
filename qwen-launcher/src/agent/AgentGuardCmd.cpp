#include "agent/AgentGuard.h"

namespace guard {

namespace {

bool isFlagOn(const QStringList& args) {
  bool hasR = false;
  bool hasF = false;
  for (const QString& raw : args) {
    const QString a = raw.toLower();
    if (a == QLatin1String("--recursive")) {
      hasR = true;
      continue;
    }
    if (a == QLatin1String("--force")) {
      hasF = true;
      continue;
    }
    const bool shortFlag = a.size() > 1 && a.startsWith('-') &&
                           !a.startsWith(QLatin1String("--"));
    if (shortFlag) {
      hasR = hasR || a.contains(QLatin1Char('r'));
      hasF = hasF || a.contains(QLatin1Char('f'));
    }
  }
  return hasR && hasF;
}

bool hitsDocsApp(const QString& lower) {
  static const QStringList names = {
      QStringLiteral("powerpnt"), QStringLiteral("excel"),
      QStringLiteral("winword"), QStringLiteral("soffice"),
      QStringLiteral("hwp")};
  for (const QString& n : names) {
    if (lower.contains(n)) {
      return true;
    }
  }
  return false;
}

}  // namespace

bool checkCommand(const QStringList& argv, QString* reason, bool autoMode) {
  auto deny = [reason](const QString& why) {
    if (reason) {
      *reason = why;
    }
    return false;
  };
  if (argv.isEmpty() || argv.first().trimmed().isEmpty()) {
    return deny(QStringLiteral("빈 명령입니다."));
  }
  const QString prog = programName(argv.first());
  const QString full = argv.join(QLatin1Char(' ')).toLower();
  if (autoMode && detail::isShellProgram(prog)) {
    return deny(QStringLiteral(
        "자동 실행 모드에서는 셸/인터프리터(%1) 실행이 차단됩니다 — "
        "확인 모드로 되돌리거나 직접 도구를 쓰세요.").arg(prog));
  }
  if ((prog == QLatin1String("rm") && isFlagOn(argv.mid(1))) ||
      (prog == QLatin1String("rm") && argv.contains(QLatin1String("/")))) {
    return deny(QStringLiteral("강제 삭제(rm -rf)는 차단됩니다."));
  }
  if (prog == QLatin1String("format") || prog.startsWith("mkfs") ||
      prog == QLatin1String("fdisk") || prog == QLatin1String("parted") ||
      prog == QLatin1String("wipefs") || prog == QLatin1String("shred")) {
    return deny(QStringLiteral("디스크 초기화/삭제 명령은 차단됩니다."));
  }
  if (prog == QLatin1String("dd") && full.contains("of=/dev/")) {
    return deny(QStringLiteral("장치에 직접 쓰는 dd 명령은 차단됩니다."));
  }
  if ((prog == QLatin1String("pkill") || prog == QLatin1String("killall")) &&
      hitsDocsApp(full)) {
    return deny(QStringLiteral("문서 프로그램 강제 종료는 차단됩니다."));
  }
  if (prog == QLatin1String("shutdown") || prog == QLatin1String("reboot") ||
      prog == QLatin1String("halt") || prog == QLatin1String("poweroff")) {
    return deny(QStringLiteral("시스템 종료/재부팅 명령은 차단됩니다."));
  }
  if (prog == QLatin1String("sudo") || prog == QLatin1String("su") ||
      prog == QLatin1String("doas")) {
    return deny(QStringLiteral("권한 상승(sudo) 명령은 차단됩니다."));
  }
  QString hidden;
  if (detail::hasDangerousPattern(full, &hidden)) {
    return deny(hidden);
  }
  return true;
}

QString describeArgv(const QStringList& argv) {
  QStringList out;
  for (const QString& a : argv) {
    const bool quote = a.contains(QLatin1Char(' ')) || a.isEmpty();
    out.append(quote ? QStringLiteral("\"%1\"").arg(a) : a);
  }
  return out.join(QLatin1Char(' '));
}

}  // namespace guard
