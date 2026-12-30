#include "ui/Theme.h"

namespace theme {

QString extraStyle() {
  return QStringLiteral(R"QSS(
/* User bubble delivery status: wait / ! failed(retry) only (no ✓ receipts) */
QPushButton#deliveryStatus { border: none; background: transparent;
  font-size: 11px; padding: 0 4px; }
QPushButton#deliveryStatus[state="wait"] { color: #8A8A9A; }
QPushButton#deliveryStatus[state="sent"] { color: #C4B5FD; }
QPushButton#deliveryStatus[state="fail"] { color: #F87171; }

/* Top-bar current working folder pill */
QToolButton#workDirBtn { border: none; background: transparent;
  color: #A5A5C0; font-size: 11px; padding: 3px 8px; }
QToolButton#workDirBtn:hover { background: rgba(70, 70, 95, 180);
  border-radius: 6px; }

/* Small stop button inside a streaming answer bubble */
QToolButton#bubbleStopBtn { border: 1px solid #5A2A2A; background: #2A1717;
  color: #F87171; border-radius: 8px; font-size: 9px; padding: 2px 7px; }
QToolButton#bubbleStopBtn:hover { background: #3A1E1E; }

/* First-run setup hint (muted one-liner instead of a warning badge) */
#setupHint { color: #8A8A9A; font-size: 11px; padding: 3px 8px; }

/* Collapsible tool card (v1.1 agent run/edit/log) */
#toolCard { background: #1C1C24; border: 1px solid #2C2C38;
  border-radius: 11px; }
QToolButton#toolToggle { border: none; background: transparent;
  color: #A78BFA; font-size: 13px; padding: 0 2px; }
QToolButton#toolToggle:hover { color: #FFFFFF; }
)QSS");
}

}  // namespace theme
