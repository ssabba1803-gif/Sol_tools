#pragma once

#include "core/MailTypes.h"

// Presentation-safe quiet alert: only a newly arrived 🔴 Now mail triggers
// the taskbar badge / alert. The OS toast popup is opt-in (default OFF).
namespace notify {

struct Action {
  bool badge = false;
  bool alert = false;
  bool toast = false;
};

Action decide(Priority priority, bool windowActive, bool toastEnabled);

}  // namespace notify
