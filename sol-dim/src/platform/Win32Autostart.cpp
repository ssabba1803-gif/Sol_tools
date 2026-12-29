#include "platform/Win32Backend.h"

#ifdef Q_OS_WIN

#include <QCoreApplication>
#include <QSettings>

namespace sdim {
namespace {

const char* kRunKey =
    "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const char* kRunValue = "SolDim";

QString runKey() { return QString::fromLatin1(kRunKey); }

QString quotedExePath() {
  QString exe = QCoreApplication::applicationFilePath();
  exe.replace(QLatin1Char('/'), QLatin1Char('\\'));
  return QStringLiteral("\"%1\"").arg(exe);
}

}  // namespace

bool Win32Backend::autostartEnabled() const {
  QSettings s(runKey(), QSettings::NativeFormat);
  return s.contains(QString::fromLatin1(kRunValue));
}

bool Win32Backend::setAutostart(bool on) {
  QSettings s(runKey(), QSettings::NativeFormat);
  const QString name = QString::fromLatin1(kRunValue);
  if (!on) {
    s.remove(name);
    s.sync();
    return s.status() == QSettings::NoError;
  }
  const QString wanted = quotedExePath();
  // Only touch the registry when the value is missing or points elsewhere;
  // an unchanged registration is left as-is.
  if (s.contains(name) && s.value(name).toString() == wanted) {
    return s.status() == QSettings::NoError;
  }
  s.setValue(name, wanted);
  s.sync();
  return s.status() == QSettings::NoError;
}

}  // namespace sdim

#endif  // Q_OS_WIN
