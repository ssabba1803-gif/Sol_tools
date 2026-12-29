#include "ui/Theme.h"

namespace theme {

QString appStyle() {
  return QStringLiteral(R"QSS(
QWidget { color: #E4E4EE;
  font-family: "Noto Sans CJK KR", "Malgun Gothic", "Segoe UI", sans-serif;
  font-size: 13px; }
#popupRoot { background: #16161D; border: 1px solid #2E2E40;
  border-radius: 16px; }
#popupTitle { color: #F3F1FF; font-size: 16px; font-weight: 700;
  background: transparent; }
#popupSub { color: #8C8CA2; font-size: 11px; background: transparent; }
QToolButton#closeBtn { border: none; background: transparent; color: #A0A0B4;
  font-size: 15px; border-radius: 8px; padding: 2px 7px; }
QToolButton#closeBtn:hover { background: #2C2C3C; color: #FFFFFF; }
#sectionCard { background: #1D1D27; border: 1px solid #2A2A3A;
  border-radius: 12px; }
#sectionLabel { color: #A78BFA; font-size: 12px; font-weight: 700;
  background: transparent; }
#fieldLabel { color: #B8B8CC; font-size: 12px; background: transparent; }
#valueLabel { color: #E9E4FF; font-size: 13px; font-weight: 700;
  background: transparent; }
#hintLabel { color: #7E7E94; font-size: 11px; background: transparent; }
#footerHint { color: #6E6E84; font-size: 10px; background: transparent; }
QSlider::groove:horizontal { height: 6px; background: #2B2B3C;
  border-radius: 3px; }
QSlider::sub-page:horizontal { background: #8B5CF6; border-radius: 3px; }
QSlider::handle:horizontal { width: 16px; height: 16px; margin: -5px 0;
  border-radius: 10px; background: #A78BFA; border: 2px solid #16161D; }
QSlider::handle:horizontal:hover { background: #C4B5FD; }
QPushButton#presetChip { background: #232331; border: 1px solid #34344A;
  color: #C9C9DC; border-radius: 12px; padding: 5px 6px; font-size: 11px; }
QPushButton#presetChip:hover { background: #2C2C3E; }
QPushButton#presetChip:checked { background: #352A66; border-color: #8B5CF6;
  color: #FFFFFF; }
QLineEdit { background: #111118; border: 1px solid #2C2C3C;
  border-radius: 8px; padding: 6px 9px; color: #EDEDF5;
  selection-background-color: #8B5CF6; }
QLineEdit:focus { border: 1px solid #8B5CF6; }
QLineEdit#hotkeyEdit { padding: 5px 9px; font-size: 12px; font-weight: 600; }
QPushButton#primaryBtn { background: #8B5CF6; color: #FFFFFF; border: none;
  border-radius: 8px; padding: 6px 14px; font-weight: 700; }
QPushButton#primaryBtn:hover { background: #7C4DF0; }
QPushButton#secondaryBtn { background: #262634; color: #D4D4E4;
  border: 1px solid #38384C; border-radius: 8px; padding: 6px 12px; }
QPushButton#secondaryBtn:hover { background: #30303F; }
QPushButton#dangerBtn { background: #2A1717; color: #F87171;
  border: 1px solid #5A2A2A; border-radius: 8px; padding: 5px 14px; }
QPushButton#dangerBtn:hover { background: #3A1E1E; }
#ruleRow { background: #15151D; border: 1px solid #2A2A3A;
  border-radius: 8px; }
#ruleField { color: #A78BFA; font-size: 10px; font-weight: 700;
  background: transparent; }
#ruleText { color: #DDDDEB; font-size: 12px; background: transparent; }
QToolButton#ruleRemove { border: none; background: transparent;
  color: #8A8AA0; font-size: 12px; border-radius: 6px; padding: 1px 5px; }
QToolButton#ruleRemove:hover { background: #3A1E1E; color: #F87171; }
QScrollArea { border: none; background: transparent; }
QScrollArea > QWidget > QWidget { background: transparent; }
QScrollBar:vertical { background: transparent; width: 8px; margin: 2px; }
QScrollBar::handle:vertical { background: #34344A; border-radius: 4px;
  min-height: 24px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
  background: transparent; }
#candidateRow { background: #191922; border: 1px solid #2A2A3A;
  border-radius: 10px; }
#candidateTitle { color: #E8E8F4; font-size: 12px; font-weight: 600;
  background: transparent; }
#candidateProc { color: #8C8CA4; font-size: 11px; background: transparent; }
#candidateBadge { color: #4ADE80; font-size: 10px; font-weight: 700;
  background: transparent; }
QPushButton#addBtn { background: #8B5CF6; color: #FFFFFF; border: none;
  border-radius: 7px; padding: 4px 10px; font-size: 11px; font-weight: 700; }
QPushButton#addBtn:hover { background: #7C4DF0; }
QPushButton#removeBtn { background: #2A1717; color: #F87171;
  border: 1px solid #5A2A2A; border-radius: 7px; padding: 4px 10px;
  font-size: 11px; }
QPushButton#removeBtn:hover { background: #3A1E1E; }
)QSS");
}

}  // namespace theme
