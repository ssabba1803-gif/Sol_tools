#include "core/NotifyPolicy.h"

namespace notify {

NotifyAction decide(bool quietNotify, bool toastPopup, bool windowActive,
                    bool ok) {
  NotifyAction a;
  if (!ok || windowActive) {
    return a;
  }
  a.badge = quietNotify;
  a.flash = quietNotify;
  a.toast = toastPopup;
  return a;
}

}  // namespace notify
