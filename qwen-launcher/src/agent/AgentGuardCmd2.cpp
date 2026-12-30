#include "agent/AgentGuard.h"

#include <QProcess>

namespace guard {
namespace detail {

QStringList stripEnv(const QStringList& cur) {
  int i = 1;
  while (i < cur.size()) {
    const QString a = cur.at(i);
    if (a == QLatin1String("--")) return cur.mid(i + 1);
    const QString splitPrefix = QStringLiteral("--split-string=");
    const bool shortOpt = a.startsWith('-') && !a.startsWith("--");
    const int sPos = shortOpt ? int(a.indexOf(QLatin1Char('S'), 1)) : -1;
    if (a == QLatin1String("-S") || a.startsWith(splitPrefix) || sPos > 0) {
      const QString attached = a.startsWith(splitPrefix)
          ? a.mid(int(splitPrefix.size()))
          : (sPos > 0 ? a.mid(sPos + 1) : QString());
      const bool inlineSpec = !attached.isEmpty() ||
                              a.startsWith(splitPrefix);
      const QString spec = inlineSpec ? attached
          : (i + 1 < cur.size() ? cur.at(i + 1) : QString());
      QStringList expanded = QProcess::splitCommand(spec);
      expanded += cur.mid(inlineSpec ? i + 1 : i + 2);
      return expanded;
    }
    if (!a.startsWith(QLatin1Char('-')) && !a.contains(QLatin1Char('='))) {
      break;
    }
    const bool takesValue = a == QLatin1String("-u") ||
                            a == QLatin1String("-C") ||
                            a == QLatin1String("--unset") ||
                            a == QLatin1String("--chdir");
    i += takesValue ? 2 : 1;
  }
  return cur.mid(i);
}

QStringList stripTimeout(const QStringList& cur) {
  int i = 1;
  while (i < cur.size() && cur.at(i).startsWith(QLatin1Char('-'))) {
    const QString a = cur.at(i);
    if (a == QLatin1String("--")) {
      ++i;
      break;
    }
    const bool takesValue =
        a == QLatin1String("-s") || a == QLatin1String("-k") ||
        a == QLatin1String("--signal") || a == QLatin1String("--kill-after");
    i += takesValue ? 2 : 1;
  }
  i += 1;  // duration argument
  if (i < cur.size() && cur.at(i) == QLatin1String("--")) ++i;
  return cur.mid(qMin(i, int(cur.size())));
}

namespace {

bool hasRecursiveFlag(const QStringList& args) {
  for (const QString& raw : args) {
    const QString a = raw.toLower();
    if (a == QLatin1String("--recursive")) return true;
    const bool shortFlag = a.size() > 1 && a.startsWith('-') &&
                           !a.startsWith(QLatin1String("--"));
    if (shortFlag && a.contains(QLatin1Char('r'))) return true;
  }
  return false;
}

bool isAbsolutePath(const QString& a) {
  if (a.startsWith(QLatin1Char('/')) || a.startsWith(QLatin1Char('\\'))) {
    return true;
  }
  return a.size() >= 2 && a.at(1) == QLatin1Char(':');
}

bool hasToken(const QStringList& args, const QString& token) {
  for (const QString& a : args) {
    if (a.compare(token, Qt::CaseInsensitive) == 0) return true;
  }
  return false;
}

QString gitSub(const QStringList& args) {
  int i = 0;
  while (i < args.size()) {
    const QString a = args.at(i);
    if (a == QLatin1String("-C") || a == QLatin1String("-c") ||
        a == QLatin1String("--git-dir") || a == QLatin1String("--work-tree")) {
      i += 2;
      continue;
    }
    if (a.startsWith('-')) {
      ++i;
      continue;
    }
    return a.toLower();
  }
  return QString();
}

bool rmAbsoluteRecursive(const QStringList& args) {
  if (!hasRecursiveFlag(args)) return false;
  for (const QString& a : args) {
    if (isAbsolutePath(a)) return true;
  }
  return false;
}

bool xargsRemoves(const QStringList& args) {
  for (const QString& a : args) {
    const QString p = programName(a);
    if (p == QLatin1String("rm") || p == QLatin1String("rmdir") ||
        p == QLatin1String("del") || p == QLatin1String("shred")) {
      return true;
    }
  }
  return false;
}

}  // namespace

bool destructiveExtended(const QStringList& eff, QString* reason) {
  if (eff.isEmpty()) return false;
  const QString prog = programName(eff.first());
  auto hit = [reason](const QString& why) {
    if (reason) *reason = why;
    return true;
  };
  if (prog == QLatin1String("rm") && rmAbsoluteRecursive(eff.mid(1))) {
    return hit(QStringLiteral(
        "절대 경로 재귀 삭제(rm -r /...)는 차단됩니다."));
  }
  if (prog == QLatin1String("find") && hasToken(eff.mid(1), "-delete")) {
    return hit(QStringLiteral("find -delete 삭제는 차단됩니다."));
  }
  if (prog == QLatin1String("git") &&
      gitSub(eff.mid(1)) == QLatin1String("clean")) {
    return hit(QStringLiteral("git clean 삭제는 차단됩니다."));
  }
  if (prog == QLatin1String("xargs") && xargsRemoves(eff.mid(1))) {
    return hit(QStringLiteral("xargs rm 삭제는 차단됩니다."));
  }
  return false;
}

}  // namespace detail
}  // namespace guard
