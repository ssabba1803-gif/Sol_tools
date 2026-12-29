#include "Theme.h"

QString Theme::styleSheet()
{
    return QString::fromUtf8(R"QSS(
* { outline: none; }
#windowFrame { background: #18181B; border: 1px solid #2E2E36;
  border-radius: 10px; }
#titleBar { background: transparent; }
#pathLabel { color: #8A8A93; font-size: 11px; padding-right: 2px;
  background: transparent; }
#titleCapsule { background: rgba(17, 17, 21, 220); border: 1px solid #393943;
  border-radius: 13px; }
#winBtn, #winClose, #menuBtn { background: transparent; border: none;
  border-radius: 7px; color: #C4C4CE; font-size: 13px; }
#winBtn:hover, #menuBtn:hover { background: #30303A; color: #FFFFFF; }
#menuBtn { font-size: 15px; font-weight: 600; }
#winClose:hover { background: #E5484D; color: #FFFFFF; }
#windowDragStrip { background: transparent; }
#hoverTip { background: #1C1C24; border: 1px solid #4A3B8C;
  border-radius: 7px; color: #E8E8EE; font-size: 11px; }
#quickOpenPanel { background: #202027; border: 1px solid #3A3A46;
  border-radius: 10px; }
#quickOpenField { background: #141418; border: 1px solid #33333D;
  border-radius: 5px; padding: 6px 8px; color: #E4E4EA; font-size: 13px;
  selection-background-color: #8B5CF6; }
#quickOpenField:focus { border: 1px solid #8B5CF6; }
#quickList { background: #18181B; border: 1px solid #2E2E36;
  border-radius: 6px; color: #C9C9D1; font-size: 12px; }
#quickList::item { padding: 4px 6px; }
#quickList::item:selected { background: #352B5E; color: #FFFFFF; }
#diffView { background: #18181B; }
#diffToolbar { background: #1B1B21; border-bottom: 1px solid #2E2E36; }
#diffTitle { color: #E8E8EE; font-size: 13px; font-weight: 600; }
#diffBadge { background: #2B2350; color: #C4B5FD; border: 1px solid #4A3B8C;
  border-radius: 9px; padding: 2px 8px; font-size: 11px; }
QToolButton[diffBtn="true"] { background: #26262E; border: 1px solid #34343E;
  border-radius: 5px; padding: 3px 8px; color: #C9C9D1; font-size: 11px; }
QToolButton[diffBtn="true"]:hover { background: #33333F; }
QToolButton[diffBtn="true"]:checked { background: #4A3B8C;
  border-color: #8B5CF6; color: #FFFFFF; }
QToolButton[diffBtn="true"]:disabled { color: #5E5E68; }
#diffPathRow { background: #17171C; border-bottom: 1px solid #2E2E36; }
#diffPathLabel { color: #8A8A93; font-size: 11px; }
#toast { background: #2A2A34; border: 1px solid #3F3F4E; border-radius: 8px;
  color: #E8E8EE; font-size: 12px; padding: 7px 14px; }
QTabBar { background: transparent; }
QTabBar::tab { background: transparent; color: #8F8F9A;
  padding: 4px 26px 4px 10px;
  border: none; border-top: 2px solid transparent; font-size: 12px; }
QTabBar::tab:hover { color: #D4D4D4; background: #1E1E25; }
QTabBar::tab:selected { background: #18181B; color: #FFFFFF;
  border-top: 2px solid #8B5CF6; }
#sideBar { background: #18181B; border-right: 1px solid #262630; }
#folderLabel { color: #A78BFA; font-weight: 600; padding: 8px 10px 4px;
  background: transparent; font-size: 12px; }
#fileTree { background: #18181B; border: none; color: #C9C9D1;
  font-size: 12px; }
#fileTree::item { height: 24px; border-radius: 5px; }
#fileTree::item:hover { background: #23232B; }
#fileTree::item:selected { background: #352B5E; color: #FFFFFF; }
QSplitter::handle { background: #262630; }
#welcomeBox { background: #18181B; }
#welcomeTitle { color: #E8E8EE; font-size: 22px; font-weight: 600; }
#welcomeSub { color: #8A8A93; font-size: 13px; }
#welcomeKeys { color: #6E6E77; font-size: 12px; }
#findBar, #gotoBar { background: #202027; border: 1px solid #3A3A46;
  border-radius: 8px; }
#findField, #replaceField, #gotoField, #globalFindField,
#globalReplaceField { background: #141418; border: 1px solid #33333D;
  border-radius: 5px; padding: 4px 7px; color: #E4E4EA; font-size: 12px;
  selection-background-color: #8B5CF6; }
#findField:focus, #replaceField:focus, #gotoField:focus,
#globalFindField:focus, #globalReplaceField:focus {
  border: 1px solid #8B5CF6; }
#countLabel { color: #9A9AA5; font-size: 11px; }
#findBtn { background: transparent; border-radius: 4px; padding: 3px 5px;
  color: #C9C9D1; font-size: 12px; }
#findBtn:hover { background: #33333F; }
#findBtn:checked { background: #4A3B8C; color: #FFFFFF; }
#findAction { background: #33333F; border-radius: 5px; padding: 4px 10px;
  color: #E4E4EA; font-size: 12px; }
#findAction:hover { background: #443A7A; }
#shortcutsPanel, #searchPanel { background: #202027; border: 1px solid #3A3A46;
  border-radius: 10px; }
#panelTitle { color: #E8E8EE; font-size: 14px; font-weight: 600; }
#panelHint { color: #8A8A93; font-size: 11px; }
#panelWarn { color: #F87171; font-size: 11px; }
#panelBtn { background: #33333F; border: none; border-radius: 5px;
  padding: 5px 12px; color: #E4E4EA; font-size: 12px; }
#panelBtn:hover { background: #443A7A; }
#panelCloseBtn { background: transparent; border: none; color: #9A9AA5;
  font-size: 13px; padding: 2px 6px; }
#panelCloseBtn:hover { color: #FFFFFF; background: #2E2E38;
  border-radius: 4px; }
#shortcutList, #searchTree { background: #18181B; border: 1px solid #2E2E36;
  border-radius: 6px; color: #C9C9D1; font-size: 12px; }
QTreeWidget::item { padding: 3px 2px; }
QTreeWidget::item:selected { background: #352B5E; color: #FFFFFF; }
QHeaderView::section { background: #1C1C22; color: #9A9AA5; border: none;
  padding: 4px; font-size: 11px; }
QCheckBox { color: #C9C9D1; font-size: 12px; spacing: 4px; }
QCheckBox::indicator { width: 13px; height: 13px; border: 1px solid #4A4A58;
  border-radius: 3px; background: #141418; }
QCheckBox::indicator:checked { background: #8B5CF6; border-color: #8B5CF6; }
QMenu { background: #25252C; border: 1px solid #3A3A46;
  border-radius: 8px; padding: 5px; color: #D4D4D4; font-size: 12px; }
QMenu::item { padding: 5px 24px 5px 12px; border-radius: 4px; }
QMenu::item:selected { background: #4A3B8C; color: #FFFFFF; }
QMenu::item:disabled { color: #5E5E68; }
QMenu::separator { height: 1px; background: #3A3A46; margin: 4px 8px; }
QScrollBar:vertical { background: transparent; width: 11px; margin: 0px; }
QScrollBar::handle:vertical { background: #3A3A46; min-height: 28px;
  border-radius: 4px; margin: 2px; }
QScrollBar::handle:vertical:hover { background: #56566A; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
  height: 0px; }
QScrollBar:horizontal { background: transparent; height: 11px; margin: 0; }
QScrollBar::handle:horizontal { background: #3A3A46; min-width: 28px;
  border-radius: 4px; margin: 2px; }
QScrollBar::handle:horizontal:hover { background: #56566A; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
  width: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QMessageBox { background: #25252C; }
QMessageBox QLabel { color: #E4E4EA; font-size: 12px; }
QMessageBox QPushButton { background: #33333F; border-radius: 5px;
  padding: 5px 14px; color: #E4E4EA; min-width: 64px; font-size: 12px; }
QMessageBox QPushButton:hover { background: #443A7A; }
)QSS");
}
