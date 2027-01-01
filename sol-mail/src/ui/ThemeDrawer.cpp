#include "ui/Theme.h"

namespace theme {

QString drawerStyle() {
  return QStringLiteral(R"QSS(
#settingsDrawer, #aiChatDrawer { background:#2B2B30;
  border-left:1px solid #3C3C46; }
QLabel#drawerTitle { color:#F0F0F8; font-size:14px; font-weight:600;
  background:transparent; }
QToolButton#drawerCloseBtn { border:none; background:transparent;
  color:#9C9CB0; font-size:14px; padding:4px 8px; border-radius:8px; }
QToolButton#drawerCloseBtn:hover { background:#3A3A44; color:#FFFFFF; }
#tabBar { background:#2B2B30; }
QPushButton#tabBtn { background:#2E2E34; border:1px solid #3C3C46;
  color:#B8B8C6; border-radius:10px; padding:6px 8px; font-size:12px; }
QPushButton#tabBtn:hover { background:#32323A; }
QPushButton#tabBtn:checked { background:#3A2C6E; border-color:#8B5CF6;
  color:#FFFFFF; font-weight:600; }
QStackedWidget, QScrollArea { background:#2B2B30; border:none; }
#drawerPage { background:#2B2B30; }
QLabel#fieldLabel { color:#B8B8C6; font-size:11px; background:transparent; }
QLabel#fieldHint { color:#9494A8; font-size:11px; background:transparent; }
QLineEdit#field, QComboBox#field, QSpinBox#field, QTimeEdit#field {
  background:#1F1F24; border:1px solid #3C3C46; border-radius:8px;
  padding:6px 9px; color:#ECECF2; font-size:12px;
  selection-background-color:#8B5CF6; }
QLineEdit#field:focus, QComboBox#field:focus, QSpinBox#field:focus,
  QTimeEdit#field:focus { border:1px solid #8B5CF6; }
QComboBox#field::drop-down { border:none; }
QComboBox QAbstractItemView { background:#2E2E34; color:#ECECF2;
  border:1px solid #3C3C46; selection-background-color:#3A2C6E; }
QPushButton#primaryBtn { background:#8B5CF6; color:#FFFFFF; border:none;
  border-radius:9px; padding:7px 16px; font-weight:600; }
QPushButton#primaryBtn:hover { background:#7C4DF0; }
QPushButton#secondaryBtn { background:#32323A; color:#D6D6E2;
  border:1px solid #3C3C46; border-radius:9px; padding:6px 12px; }
QPushButton#secondaryBtn:hover { background:#3A3A44; }
QPushButton#dangerBtn { background:#3A1E1E; color:#F87171;
  border:1px solid #5A2A2A; border-radius:9px; padding:5px 11px; }
QPushButton#dangerBtn:hover { background:#4A2525; }
QLabel#statusMsg { color:#B8B8C6; font-size:11px; background:transparent; }
QCheckBox { color:#D0D0DA; font-size:12px; background:transparent;
  spacing:6px; }
#candidateCard { background:#2E2E34; border:1px solid #3C3C46;
  border-radius:10px; }
QLabel#candTitle { color:#ECECF2; font-size:12px; font-weight:600;
  background:transparent; }
QLabel#candDetail { color:#B8B8C6; font-size:11px; background:transparent; }
#aiChatTitle { color:#F0F0F8; font-size:14px; font-weight:600;
  background:transparent; }
QLabel#aiChatContext { color:#9C9CB0; font-size:11px;
  background:transparent; }
QLabel#aiChatModelInfo { color:#B4A4F5; font-size:11px;
  background:transparent; }
QPlainTextEdit#aiChatLog { background:#1F1F24; color:#ECECF2;
  border:1px solid #3C3C46; border-radius:10px; padding:8px;
  font-size:12px; }
QPlainTextEdit#aiChatLog:disabled { color:#B8B8C6; }
QLineEdit#aiChatInput { background:#1F1F24; border:1px solid #3C3C46;
  border-radius:9px; padding:6px 9px; color:#ECECF2; font-size:12px;
  selection-background-color:#8B5CF6; }
QLineEdit#aiChatInput:focus { border:1px solid #8B5CF6; }
QFrame#aiActionCard { background:#2E2E34; border:1px solid #8B5CF6;
  border-radius:10px; }
QLabel#aiActionText { color:#ECECF2; font-size:12px;
  background:transparent; }
QLabel#aiActionHint { color:#B8B8C6; font-size:11px;
  background:transparent; }
)QSS");
}

}  // namespace theme
