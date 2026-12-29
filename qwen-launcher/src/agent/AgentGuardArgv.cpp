#include "agent/AgentGuard.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QProcess>

namespace guard {

namespace {

bool isPlainArg(const QString& a) {
  if (a.isEmpty()) return false;
  for (const QChar c : a) {
    const ushort u = c.unicode();
    if (u <= 0x20 || u == 0x7F) return false;
    if (QStringLiteral("\"'\\$`;&|<>()*?{}[]~!#").contains(c)) return false;
  }
  return true;
}

QString quoteArg(const QString& a) {
  QString s;
  s.reserve(a.size() + 2);
  s.append(QLatin1Char('"'));
  for (const QChar c : a) {
    if (c == QLatin1Char('\\')) {
      s += QLatin1String("\\\\");
    } else if (c == QLatin1Char('"')) {
      s += QLatin1String("\\\"");
    } else if (c == QLatin1Char('\n')) {
      s += QLatin1String("\\n");
    } else if (c == QLatin1Char('\r')) {
      s += QLatin1String("\\r");
    } else if (c == QLatin1Char('\t')) {
      s += QLatin1String("\\t");
    } else {
      s.append(c);
    }
  }
  s.append(QLatin1Char('"'));
  return s;
}

}  // namespace

QString describeArgv(const QStringList& argv) {
  QStringList out;
  for (const QString& a : argv) {
    out.append(isPlainArg(a) ? a : quoteArg(a));
  }
  return out.join(QLatin1Char(' '));
}

QStringList runArgvFromArgs(const QJsonObject& args) {
  const QString program =
      args.value(QStringLiteral("program")).toString().trimmed();
  if (program.isEmpty()) {
    return QProcess::splitCommand(
        args.value(QStringLiteral("command")).toString());
  }
  QStringList argv;
  argv << program;
  for (const QJsonValue& v : args.value(QStringLiteral("args")).toArray()) {
    argv << v.toString();
  }
  return argv;
}

}  // namespace guard
