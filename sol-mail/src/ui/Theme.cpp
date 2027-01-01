#include "ui/Theme.h"

namespace theme {

QString appStyle() {
  return baseStyle() + mailStyle() + drawerStyle();
}

QString baseStyle() {
  return QStringLiteral(R"QSS(
QWidget { background:#26262B; color:#ECECF2;
  font-family:"Arial Narrow","Pretendard","Malgun Gothic",sans-serif;
  font-size:13px; }
QToolTip { background:#2E2E34; color:#ECECF2; border:1px solid #3C3C46;
  padding:4px 6px; }
#root, #body { background:#26262B; }
#topBar { background:#2B2B30; border-bottom:1px solid #3C3C46; }
#appIcon { background:transparent; }
QToolButton#barBtn { border:none; background:transparent; color:#C9C9D6;
  font-size:15px; padding:2px 7px; border-radius:8px; }
QToolButton#barBtn:hover { background:#3A3A44; color:#FFFFFF; }
QToolButton#barBtn:checked { background:#3A2C6E; color:#FFFFFF; }
QToolButton#winBtn, QToolButton#closeWinBtn { border:none;
  background:transparent; color:#B8B8C6; font-size:13px; padding:4px 10px;
  border-radius:7px; }
QToolButton#winBtn:hover { background:#3A3A44; color:#FFFFFF; }
QToolButton#closeWinBtn:hover { background:#C42B1C; color:#FFFFFF; }
QLineEdit#searchBox { background:#1F1F24; border:1px solid #3C3C46;
  border-radius:15px; padding:6px 12px; color:#ECECF2; font-size:12px;
  selection-background-color:#8B5CF6; }
QLineEdit#searchBox:focus { border:1px solid #8B5CF6; }
QPushButton#chipBtn { background:#2E2E34; border:1px solid #3C3C46;
  color:#B8B8C6; border-radius:11px; padding:3px 10px; font-size:11px; }
QPushButton#chipBtn:hover { background:#32323A; color:#ECECF2; }
QPushButton#chipBtn:checked { background:#3A2C6E; border-color:#8B5CF6;
  color:#FFFFFF; }
#pwBanner { background:#2B2214; border-bottom:1px solid #4A3A1A; }
QLabel#statusBadge { background:#2E2E34; border:1px solid #3C3C46;
  border-radius:10px; color:#B8B8C6; font-size:11px; padding:3px 10px; }
QSplitter#mainSplitter::handle { background:#2B2B30; }
QSplitter#mainSplitter::handle:hover { background:#8B5CF6; }
QSplitter#mainSplitter::handle:pressed { background:#A78BFA; }
QPushButton#pwBannerBtn { background:transparent; border:none;
  color:#FBBF24; font-size:12px; text-align:left; padding:5px 8px; }
QPushButton#pwBannerBtn:hover { color:#FDE68A; }
#listPane { background:#26262B; border-right:1px solid #3C3C46; }
QPushButton#segmentBtn { background:#2E2E34; border:1px solid #3C3C46;
  color:#B8B8C6; border-radius:9px; padding:5px 10px; font-size:12px; }
QPushButton#segmentBtn:hover { background:#32323A; }
QPushButton#segmentBtn:checked { background:#3A2C6E; border-color:#8B5CF6;
  color:#FFFFFF; font-weight:600; }
QLabel#countLabel { color:#9C9CB0; font-size:11px; background:transparent; }
QPushButton#cleanupBanner { background:#2A3442; border:1px solid #3C4E66;
  color:#A9CDF5; border-radius:10px; padding:7px 10px; text-align:left;
  font-size:12px; }
QPushButton#cleanupBanner:hover { background:#323F52; }
#folderTree { background:#2B2B30; border:none; color:#C9C9D6;
  font-size:12px; outline:0; }
#folderTree::item { height:28px; border-radius:7px; padding:0 4px; }
#folderTree::item:hover { background:#32323A; }
#folderTree::item:selected { background:#3A2C6E; color:#FFFFFF; }
QScrollBar:vertical { background:transparent; width:8px; margin:2px; }
QScrollBar::handle:vertical { background:#4A4A56; border-radius:4px;
  min-height:30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
QMenu { background:#2E2E34; border:1px solid #3C3C46; padding:4px; }
QMenu::item { color:#ECECF2; padding:6px 18px; border-radius:6px; }
QMenu::item:selected { background:#3A2C6E; }
)QSS");
}

}  // namespace theme
