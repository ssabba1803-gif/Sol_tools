#include "ui/Theme.h"

namespace theme {

QString drawerStyle() {
  return QStringLiteral(R"QSS(
#settingsDrawer { background:#18181B; border-left:1px solid #26262E; }
QLabel#drawerTitle { color:#F0F0F8; font-size:14px; font-weight:600;
  background:transparent; }
QToolButton#drawerCloseBtn { border:none; background:transparent;
  color:#9A9AAA; font-size:14px; padding:4px 8px; border-radius:8px; }
QToolButton#drawerCloseBtn:hover { background:#2A2A36; color:#FFFFFF; }
#tabBar { background:#18181B; }
QPushButton#tabBtn { background:#1E1E26; border:1px solid #2E2E3A;
  color:#A9A9BC; border-radius:10px; padding:6px 8px; font-size:12px; }
QPushButton#tabBtn:checked { background:#3A2C6E; border-color:#8B5CF6;
  color:#FFFFFF; font-weight:600; }
QStackedWidget, QScrollArea { background:#18181B; border:none; }
#drawerPage { background:#18181B; }
QLabel#fieldLabel { color:#9696A6; font-size:11px; background:transparent; }
QLabel#fieldHint { color:#77778A; font-size:11px; background:transparent; }
QLineEdit#field, QComboBox#field, QSpinBox#field, QTimeEdit#field {
  background:#111116; border:1px solid #2C2C38; border-radius:8px;
  padding:6px 9px; color:#EDEDF5; font-size:12px;
  selection-background-color:#8B5CF6; }
QLineEdit#field:focus, QComboBox#field:focus, QSpinBox#field:focus,
  QTimeEdit#field:focus { border:1px solid #8B5CF6; }
QComboBox#field::drop-down { border:none; }
QComboBox QAbstractItemView { background:#1C1C24; color:#E4E4EE;
  border:1px solid #34344A; selection-background-color:#3A2C6E; }
QPushButton#primaryBtn { background:#8B5CF6; color:#FFFFFF; border:none;
  border-radius:9px; padding:7px 16px; font-weight:600; }
QPushButton#primaryBtn:hover { background:#7C4DF0; }
QPushButton#secondaryBtn { background:#262632; color:#D0D0DE;
  border:1px solid #383848; border-radius:9px; padding:6px 12px; }
QPushButton#secondaryBtn:hover { background:#30303E; }
QPushButton#dangerBtn { background:#2A1717; color:#F87171;
  border:1px solid #5A2A2A; border-radius:9px; padding:5px 11px; }
QPushButton#dangerBtn:hover { background:#3A1E1E; }
QLabel#statusMsg { color:#9A9AAA; font-size:11px; background:transparent; }
QCheckBox { color:#C9C9DA; font-size:12px; background:transparent;
  spacing:6px; }
#candidateCard { background:#1D1D26; border:1px solid #2E2E3A;
  border-radius:10px; }
QLabel#candTitle { color:#EDEDF5; font-size:12px; font-weight:600;
  background:transparent; }
QLabel#candDetail { color:#9A9AAA; font-size:11px; background:transparent; }
)QSS");
}

}  // namespace theme
