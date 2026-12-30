#include "agent/AgentGuard.h"

#include <QProcess>

namespace guard {
namespace detail {

namespace {

QStringList afterOptions(const QStringList& cur, const QStringList& valueOpts,
                         int skipCount) {
  int i = 1;
  while (i < cur.size() && cur.at(i).startsWith(QLatin1Char('-'))) {
    const QString a = cur.at(i);
    if (a == QLatin1String("--")) {
      ++i;
      break;
    }
    i += valueOpts.contains(a) ? 2 : 1;
  }
  i = qMin(i + skipCount, int(cur.size()));
  return cur.mid(i);
}

bool isNumber(const QString& s) {
  const QString t = s.trimmed();
  if (t.isEmpty()) {
    return false;
  }
  bool ok = false;
  t.toLongLong(&ok);
  return ok;
}

bool isHexMask(const QString& raw) {
  QString s = raw;
  if (s.startsWith(QLatin1String("0x"), Qt::CaseInsensitive)) {
    s = s.mid(2);
  }
  if (s.isEmpty()) {
    return false;
  }
  for (const QChar c : s) {
    const ushort u = c.toLower().unicode();
    const bool digit = u >= '0' && u <= '9';
    if (!digit && (u < 'a' || u > 'f')) {
      return false;
    }
  }
  return true;
}

QStringList stripTaskset(const QStringList& cur) {
  QStringList tail = afterOptions(
      cur, {QStringLiteral("-c"), QStringLiteral("--cpu-list")}, 0);
  if (tail.size() > 1 && isHexMask(tail.first())) {
    tail = tail.mid(1);
  }
  return tail;
}

QStringList stripChrt(const QStringList& cur) {
  QStringList tail = afterOptions(cur, {}, 0);
  if (tail.size() > 1 && isNumber(tail.first())) {
    tail = tail.mid(1);
  }
  return tail;
}

QStringList stripWatch(const QStringList& cur) {
  const QStringList tail =
      afterOptions(cur, {QStringLiteral("-n"), QStringLiteral("--interval")},
                   0);
  return QProcess::splitCommand(tail.join(QLatin1Char(' ')));
}

QStringList stripOne(const QString& p, const QStringList& cur) {
  if (p == QLatin1String("env")) return stripEnv(cur);
  if (p == QLatin1String("timeout")) return stripTimeout(cur);
  if (p == QLatin1String("busybox")) return cur.mid(1);
  if (p == QLatin1String("nohup") || p == QLatin1String("setsid") ||
      p == QLatin1String("command")) {
    return afterOptions(cur, {}, 0);
  }
  if (p == QLatin1String("exec")) {
    return afterOptions(cur, {QStringLiteral("-a")}, 0);
  }
  if (p == QLatin1String("nice")) {
    return afterOptions(cur, {QStringLiteral("-n"),
                              QStringLiteral("--adjustment")}, 0);
  }
  if (p == QLatin1String("stdbuf")) {
    return afterOptions(
        cur,
        {QStringLiteral("-i"), QStringLiteral("-o"), QStringLiteral("-e"),
         QStringLiteral("--input"), QStringLiteral("--output"),
         QStringLiteral("--error")},
        0);
  }
  if (p == QLatin1String("time")) {
    return afterOptions(
        cur,
        {QStringLiteral("-f"), QStringLiteral("--format"),
         QStringLiteral("-o"), QStringLiteral("--output")},
        0);
  }
  if (p == QLatin1String("ionice")) {
    return afterOptions(
        cur,
        {QStringLiteral("-c"), QStringLiteral("--class"),
         QStringLiteral("-n"), QStringLiteral("--classdata")},
        0);
  }
  if (p == QLatin1String("taskset")) {
    return stripTaskset(cur);
  }
  if (p == QLatin1String("chrt")) {
    return stripChrt(cur);
  }
  if (p == QLatin1String("watch")) {
    return stripWatch(cur);
  }
  return QStringList();
}

}  // namespace

QStringList unwrapWrappers(const QStringList& argv) {
  QStringList cur = argv;
  for (int n = 0; n < 6 && !cur.isEmpty(); ++n) {
    const QString p = programName(cur.first());
    const QStringList next = stripOne(p, cur);
    if (next.isEmpty() && p != QLatin1String("busybox")) {
      break;
    }
    cur = next;
  }
  return cur;
}

}  // namespace detail
}  // namespace guard
