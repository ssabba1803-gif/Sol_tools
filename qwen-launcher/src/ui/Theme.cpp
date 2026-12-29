#include "ui/Theme.h"

namespace theme {

QString appStyle() {
  return QStringLiteral(R"QSS(
QWidget { background: #141418; color: #E4E4EE;
  font-family: "Noto Sans CJK KR", "Malgun Gothic", "Segoe UI", sans-serif;
  font-size: 13px; }
QToolTip { background: #262632; color: #E4E4EE; border: 1px solid #3A3A4A;
  padding: 4px 6px; }

/* Floating overlay header (no top bar) */
#TitleBar { background: transparent; }
#floatPill { background: rgba(32, 32, 42, 215);
  border: 1px solid rgba(72, 72, 94, 190); border-radius: 17px; }
QToolButton#floatBtn { border: none; background: transparent;
  color: #D5D5E2; font-size: 15px; padding: 4px 9px; border-radius: 11px; }
QToolButton#floatBtn:hover { background: rgba(70, 70, 95, 200); }
QToolButton#floatBtn:checked { background: #3A2C6E; color: #FFFFFF; }
QToolButton#floatCloseBtn { border: none; background: transparent;
  color: #D5D5E2; font-size: 15px; padding: 4px 10px; border-radius: 11px; }
QToolButton#floatCloseBtn:hover { background: #C42B1C; color: #FFFFFF; }
#statusBadge { border-radius: 10px; padding: 3px 10px; font-size: 11px; }
#statusBadge[state="0"] { background: rgba(51, 41, 15, 230); color: #FBBF24; }
#statusBadge[state="2"] { background: rgba(58, 26, 26, 230); color: #F87171; }

#chatArea { background: #141418; border: none; }
#chatCanvas { background: #141418; }

#userBubble { background: #8B5CF6; color: #FFFFFF; border-radius: 15px;
  padding: 8px 13px; font-size: 13px; }
#userAttach { background: #23233A; color: #B9B9E8; border: 1px solid #343456;
  border-radius: 10px; padding: 2px 10px; font-size: 11px; }
QPushButton#userAttach { border: 1px solid #343456; }
QPushButton#userAttach:hover { background: #2E2E4E; }
#assistantBubble { background: #22222A; border: 1px solid #2C2C38;
  border-radius: 14px; }
#assistantText { color: #E4E4EE; font-size: 13px; background: transparent; }
#streamFooter { color: #8A8A9A; font-size: 10px; background: transparent; }
#noticeLabel { color: #8A8A9A; font-size: 12px; padding: 2px 16px; }
#typingBubble { background: #1C1C24; border: 1px solid #2C2C38;
  border-radius: 13px; }

#codeBlock { background: #1B1B22; border: 1px solid #2C2C38;
  border-radius: 9px; }
#codeLang { color: #7C7C90; font-size: 10px; background: transparent; }
QToolButton#copyBtn { border: none; background: transparent;
  color: #9A9AA8; font-size: 13px; padding: 1px 5px; border-radius: 6px; }
QToolButton#copyBtn:hover { background: #2E2E3C; color: #FFFFFF; }

#logCard { background: #1C1C24; border: 1px solid #2C2C38;
  border-radius: 11px; }
#cardTitle { color: #C4B5FD; font-size: 12px; font-weight: 600;
  background: transparent; }
#cardBadge { color: #7E7E92; font-size: 10px; background: transparent; }
QPlainTextEdit#logText { background: #16161C; color: #C7C7D1;
  border: none; border-radius: 7px; padding: 6px;
  font-family: "Consolas", "Noto Sans Mono CJK KR", monospace;
  font-size: 12px; }

#confirmCard { background: #1E1E28; border: 1px solid #4C3D8A;
  border-radius: 12px; }
#commandBox { background: #15151C; color: #D6D6E6; border-radius: 7px;
  padding: 6px 9px; font-size: 12px;
  font-family: "Consolas", "Noto Sans Mono CJK KR", monospace; }
#runCard { background: #1C1C24; border: 1px solid #2C2C38;
  border-radius: 11px; }
#runStatus { font-size: 11px; background: transparent; }

QPushButton#primaryBtn { background: #8B5CF6; color: #FFFFFF;
  border: none; border-radius: 9px; padding: 7px 16px; font-weight: 600; }
QPushButton#primaryBtn:hover { background: #7C4DF0; }
QPushButton#primaryBtn:disabled { background: #4B3D7A; color: #B9B9D6; }
QPushButton#secondaryBtn { background: #262632; color: #D0D0DE;
  border: 1px solid #383848; border-radius: 9px; padding: 7px 14px; }
QPushButton#secondaryBtn:hover { background: #30303E; }
QPushButton#dangerBtn { background: #2A1717; color: #F87171;
  border: 1px solid #5A2A2A; border-radius: 9px; padding: 6px 12px; }
QPushButton#dangerBtn:hover { background: #3A1E1E; }

#inputShell { background: #141418; border-top: 1px solid #202028; }
#inputFrame { background: #1E1E24; border: 1px solid #30303C;
  border-radius: 20px; }
QPlainTextEdit#inputEdit { background: transparent; border: none;
  color: #E8E8F2; font-size: 13px; padding: 4px;
  selection-background-color: #8B5CF6; }
QToolButton#plusBtn { border: none; background: #262632; color: #D0D0DE;
  border-radius: 15px; font-size: 17px; }
QToolButton#plusBtn:hover { background: #34344A; }
QToolButton#sendBtn { border: none; background: #8B5CF6; color: #FFFFFF;
  border-radius: 17px; font-size: 15px; font-weight: 700; }
QToolButton#sendBtn:hover { background: #7C4DF0; }
QToolButton#stopBtn { border: 1px solid #EF4444; background: #2A1717;
  color: #F87171; border-radius: 17px; font-size: 12px; }
QToolButton#stopBtn:hover { background: #3A1E1E; }

#settingsDrawer { background: #18181B; border-left: 1px solid #26262E; }
QLabel#drawerTitle { color: #F0F0F8; font-size: 14px; font-weight: 600;
  background: transparent; }
QLabel#fieldLabel { color: #9696A6; font-size: 11px; background: transparent; }
QLineEdit#field, QComboBox#field, QSpinBox#field, QDoubleSpinBox#field,
  QPlainTextEdit#fieldText {
  background: #111116; border: 1px solid #2C2C38; border-radius: 8px;
  padding: 6px 9px; color: #EDEDF5; font-size: 12px;
  selection-background-color: #8B5CF6; }
QLineEdit#field:focus, QComboBox#field:focus, QSpinBox#field:focus,
  QDoubleSpinBox#field:focus, QPlainTextEdit#fieldText:focus {
  border: 1px solid #8B5CF6; }
QComboBox#field::drop-down { border: none; }
QComboBox QAbstractItemView { background: #1C1C24; color: #E4E4EE;
  border: 1px solid #34344A; selection-background-color: #3A2C6E; }
#statusBox { background: #16161E; border: 1px solid #2C2C38;
  border-radius: 9px; }
#statusGood { color: #4ADE80; font-size: 11px; background: transparent; }
#statusSub { color: #9A9AAA; font-size: 11px; background: transparent; }
QPushButton#presetBtn { background: #22222C; border: 1px solid #34344A;
  color: #C9C9DA; border-radius: 13px; padding: 4px 8px; font-size: 11px; }
QPushButton#presetBtn:hover { background: #2C2C3A; }
QPushButton#presetBtn:checked { background: #3A2C6E; border-color: #8B5CF6;
  color: #FFFFFF; }
#divider { background: #26262E; }

QScrollArea { border: none; }
QScrollBar:vertical { background: transparent; width: 8px; margin: 2px; }
QScrollBar::handle:vertical { background: #34343F; border-radius: 4px;
  min-height: 30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
  background: transparent; }

QMenu { background: #1C1C24; border: 1px solid #34344A; padding: 4px; }
QMenu::item { color: #DADAE6; padding: 6px 18px; border-radius: 6px; }
QMenu::item:selected { background: #3A2C6E; }
)QSS") + extraStyle();
}

}  // namespace theme
