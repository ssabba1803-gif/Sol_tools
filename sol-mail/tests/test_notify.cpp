#include <QCoreApplication>
#include <QTemporaryDir>

#include "Check.h"
#include "core/AppSettings.h"
#include "core/NotifyPolicy.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  // Quiet alert policy: only a new 🔴 Now mail, and only while inactive.
  notify::Action a = notify::decide(Priority::Now, false, false);
  CHECK(a.badge && a.alert && !a.toast);
  a = notify::decide(Priority::Now, false, true);
  CHECK(a.badge && a.alert && a.toast);
  a = notify::decide(Priority::Now, true, true);
  CHECK(!a.badge && !a.alert && !a.toast);
  a = notify::decide(Priority::Waiting, false, true);
  CHECK(!a.badge && !a.alert && !a.toast);
  a = notify::decide(Priority::Info, false, true);
  CHECK(!a.badge && !a.alert && !a.toast);
  a = notify::decide(Priority::Unknown, false, true);
  CHECK(!a.badge && !a.alert && !a.toast);

  // OS toast popup is OFF by default and opt-in only via settings.
  QTemporaryDir tmp;
  const QString ini = tmp.path() + "/settings.ini";
  const AppSettings def = AppSettings::load(ini);
  CHECK(!def.importantToast);
  AppSettings s = def;
  s.importantToast = true;
  CHECK(s.save(ini));
  CHECK(AppSettings::load(ini).importantToast);
  return finishTest("sol_notify_tests");
}
