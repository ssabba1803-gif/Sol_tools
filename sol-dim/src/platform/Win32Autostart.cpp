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

}  // namespace

bool Win32Backend::autostartEnabled() const {
  QSettings s(runKey(), QSettings::NativeFormat);
  return s.contains(QString::fromLatin1(kRunValue));
}

bool Win32Backend::setAutostart(bool on) {
  QSettings s(runKey(), QSettings::NativeFormat);
  if (!on) {
    s.remove(QString::fromLatin1(kRunValue));
    s.sync();
    return s.status() == QSettings::NoError;
  }
  QString exe = QCoreApplication::applicationFilePath();
  exe.replace(QLatin1Char('/'), QLatin1Char('\\'));
  s.setValue(QString::fromLatin1(kRunValue), QStringLiteral("\"%1\"").arg(exe));
  s.sync();
  return s.status() == QSettings::NoError;
}

}  // namespace sdim

#endif  // Q_OS_WIN
