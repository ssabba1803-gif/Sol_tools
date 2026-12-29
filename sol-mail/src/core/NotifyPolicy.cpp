#include "core/NotifyPolicy.h"

namespace notify {

Action decide(Priority priority, bool windowActive, bool toastEnabled) {
  Action a;
  if (priority != Priority::Now) {
    return a;
  }
  if (windowActive) {
    return a;
  }
  a.badge = true;
  a.alert = true;
  a.toast = toastEnabled;
  return a;
}

}  // namespace notify
