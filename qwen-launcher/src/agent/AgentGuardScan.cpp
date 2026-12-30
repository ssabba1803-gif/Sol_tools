#include "agent/AgentGuard.h"

#include <QProcess>
#include <QRegularExpression>

namespace guard {
namespace detail {

namespace {

bool isShellName(const QString& prog) {
  static const QStringList list = {
      QStringLiteral("sh"), QStringLiteral("bash"), QStringLiteral("cmd"),
      QStringLiteral("powershell"), QStringLiteral("pwsh"),
      QStringLiteral("wscript"), QStringLiteral("cscript"),
      QStringLiteral("mshta"), QStringLiteral("dash"),
      QStringLiteral("zsh"), QStringLiteral("ksh"), QStringLiteral("fish"),
      QStringLiteral("csh"), QStringLiteral("tcsh"), QStringLiteral("ash"),
      QStringLiteral("mksh"), QStringLiteral("yash")};
  return list.contains(prog);
}

bool flagPair(const QStringList& args) {
  bool hasR = false;
  bool hasF = false;
  for (const QString& raw : args) {
    const QString a = raw.toLower();
    const bool shortFlag = a.size() > 1 && a.startsWith('-') &&
                           !a.startsWith(QLatin1String("--"));
    hasR = hasR || a == QLatin1String("--recursive") ||
           (shortFlag && a.contains(QLatin1Char('r')));
    hasF = hasF || a == QLatin1String("--force") ||
           (shortFlag && a.contains(QLatin1Char('f')));
  }
  return hasR && hasF;
}

bool hitsDocs(const QString& lower) {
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

// Arguments following every occurrence of a program name in a command line.
QStringList tailArgs(const QString& lower, const QString& pattern) {
  QStringList out;
  const QRegularExpression re(QStringLiteral(
      R"((?:^|[^a-z0-9_])(?:%1)\s+([^;&|]*))").arg(pattern));
  auto it = re.globalMatch(lower);
  while (it.hasNext()) {
    out.append(it.next().captured(1));
  }
  return out;
}

bool hasFlagPair(const QStringList& args, const QStringList& aKeys,
                 const QStringList& bKeys) {
  bool a = false;
  bool b = false;
  for (const QString& raw : args) {
    const QString t = raw.toLower();
    a = a || aKeys.contains(t);
    b = b || bKeys.contains(t);
  }
  return a && b;
}

}  // namespace

bool isShellProgram(const QString& prog) { return isShellName(prog); }

bool hasDangerousPattern(const QString& lower, QString* reason) {
  auto hit = [reason](const QString& why) {
    if (reason) {
      *reason = why;
    }
    return true;
  };
  if (extendedShellPatterns(lower, reason)) {
    return true;
  }
  for (const QString& rest :
       tailArgs(lower, QStringLiteral("rm(?:[.]exe)?"))) {
    if (flagPair(QProcess::splitCommand(rest))) {
      return hit(QStringLiteral(
          "셸에 숨긴 강제 삭제(rm -rf)는 차단됩니다."));
    }
  }
  for (const QString& rest : tailArgs(
           lower, QStringLiteral("(?:rd|rmdir|del|erase)(?:[.]exe)?"))) {
    const QStringList a = QProcess::splitCommand(rest);
    const bool slashRep = a.contains(QLatin1String("/s")) &&
                          a.contains(QLatin1String("/q"));
    const bool psRep =
        hasFlagPair(a, {QStringLiteral("-recurse"), QStringLiteral("-r")},
                    {QStringLiteral("-force"), QStringLiteral("-fo")});
    if (slashRep || psRep) {
      return hit(QStringLiteral(
          "강제 폴더/파일 삭제(/s /q, -Recurse -Force)는 차단됩니다."));
    }
  }
  for (const QString& rest :
       tailArgs(lower, QStringLiteral("remove-item|ri"))) {
    const QStringList a = QProcess::splitCommand(rest);
    if (hasFlagPair(a, {QStringLiteral("-recurse"), QStringLiteral("-r")},
                    {QStringLiteral("-force"), QStringLiteral("-fo")})) {
      return hit(QStringLiteral(
          "PowerShell 재귀 강제 삭제(Remove-Item -Recurse -Force)는 "
          "차단됩니다."));
    }
  }
  for (const QString& rest :
       tailArgs(lower, QStringLiteral("taskkill|stop-process"))) {
    const QString r = rest.toLower();
    if (hitsDocs(r) || r.contains(QLatin1String("/pid"))) {
      return hit(QStringLiteral(
          "문서 프로그램 또는 PID 강제 종료는 차단됩니다."));
    }
  }
  static const QRegularExpression shutil(
      QStringLiteral(R"(shutil\s*\.\s*rmtree)"));
  if (shutil.match(lower).hasMatch()) {
    return hit(QStringLiteral("파이썬 shutil.rmtree 삭제는 차단됩니다."));
  }
  static const QRegularExpression syscmd(QStringLiteral(
      R"((?:^|[;&|]|\s)(?:(?:format|shutdown|reboot|poweroff)(?:\s|$)|mkfs))"));
  if (syscmd.match(lower).hasMatch()) {
    return hit(QStringLiteral(
        "디스크 초기화/시스템 종료 명령은 차단됩니다."));
  }
  return false;
}

}  // namespace detail
}  // namespace guard
