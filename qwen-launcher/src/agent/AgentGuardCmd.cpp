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

bool isBadRm(const QStringList& argv, const QString& prog) {
  if (prog != QLatin1String("rm")) return false;
  if (isFlagOn(argv.mid(1))) return true;
  for (const QString& a : argv.mid(1)) {
    if (a == QLatin1String("/") || a == QLatin1String("/*")) return true;
  }
  return false;
}

bool isDiskWipe(const QString& p) {
  return p == QLatin1String("format") ||
         p.startsWith(QLatin1String("mkfs")) ||
         p == QLatin1String("fdisk") || p == QLatin1String("parted") ||
         p == QLatin1String("wipefs") || p == QLatin1String("shred");
}

bool isPowerOff(const QString& p) {
  return p == QLatin1String("shutdown") || p == QLatin1String("reboot") ||
         p == QLatin1String("halt") || p == QLatin1String("poweroff");
}

bool isElevate(const QString& p) {
  return p == QLatin1String("sudo") || p == QLatin1String("su") ||
         p == QLatin1String("doas");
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
  const QStringList eff = detail::unwrapWrappers(argv);
  const QString effProg = eff.isEmpty() ? prog : programName(eff.first());
  const QString full = argv.join(QLatin1Char(' ')).toLower();
  if (autoMode && detail::isShellProgram(effProg)) {
    return deny(QStringLiteral(
        "자동 실행 모드에서는 셸/인터프리터(%1) 실행이 차단됩니다 — "
        "확인 모드로 되돌리거나 직접 도구를 쓰세요.").arg(effProg));
  }
  QString autoWhy;
  if (autoMode && detail::autoModeInlineBlocked(eff, &autoWhy)) {
    return deny(autoWhy);
  }
  if (isBadRm(argv, prog) || isBadRm(eff, effProg)) {
    return deny(QStringLiteral("강제 삭제(rm -rf)는 차단됩니다."));
  }
  QString extWhy;
  if (detail::destructiveExtended(eff, &extWhy)) {
    return deny(extWhy);
  }
  if (isDiskWipe(prog) || isDiskWipe(effProg)) {
    return deny(QStringLiteral("디스크 초기화/삭제 명령은 차단됩니다."));
  }
  if ((prog == QLatin1String("dd") || effProg == QLatin1String("dd")) &&
      full.contains("of=/dev/")) {
    return deny(QStringLiteral("장치에 직접 쓰는 dd 명령은 차단됩니다."));
  }
  const bool killer = prog == QLatin1String("pkill") ||
                      prog == QLatin1String("killall") ||
                      effProg == QLatin1String("pkill") ||
                      effProg == QLatin1String("killall");
  if (killer && hitsDocsApp(full)) {
    return deny(QStringLiteral("문서 프로그램 강제 종료는 차단됩니다."));
  }
  if (isPowerOff(prog) || isPowerOff(effProg)) {
    return deny(QStringLiteral("시스템 종료/재부팅 명령은 차단됩니다."));
  }
  if (isElevate(prog) || isElevate(effProg)) {
    return deny(QStringLiteral("권한 상승(sudo) 명령은 차단됩니다."));
  }
  QString hidden;
  if (detail::hasDangerousPattern(full, &hidden)) {
    return deny(hidden);
  }
  return true;
}

}  // namespace guard
