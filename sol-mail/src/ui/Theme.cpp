#include "ui/Theme.h"

namespace theme {

QString appStyle() {
  return baseStyle() + mailStyle() + drawerStyle();
}

QString baseStyle() {
  return QStringLiteral(R"QSS(
QWidget { background:#141418; color:#E4E4EE;
  font-family:"Arial Narrow","Pretendard","Malgun Gothic",sans-serif;
  font-size:13px; }
QToolTip { background:#262632; color:#E4E4EE; border:1px solid #3A3A4A;
  padding:4px 6px; }
#root, #body { background:#141418; }
#topBar { background:#18181C; border-bottom:1px solid #23232C; }
#appIcon { background:transparent; }
QToolButton#barBtn { border:none; background:transparent; color:#C9C9D8;
  font-size:16px; padding:2px 6px; border-radius:8px; }
QToolButton#barBtn:hover { background:#2A2A36; color:#FFFFFF; }
QToolButton#winBtn, QToolButton#closeWinBtn { border:none;
  background:transparent; color:#B8B8C8; font-size:13px; padding:4px 10px;
  border-radius:7px; }
QToolButton#winBtn:hover { background:#2C2C3A; color:#FFFFFF; }
QToolButton#closeWinBtn:hover { background:#C42B1C; color:#FFFFFF; }
QLineEdit#searchBox { background:#101015; border:1px solid #2C2C38;
  border-radius:15px; padding:6px 12px; color:#EDEDF5; font-size:12px;
  selection-background-color:#8B5CF6; }
QLineEdit#searchBox:focus { border:1px solid #8B5CF6; }
QPushButton#chipBtn { background:#1F1F28; border:1px solid #34344A;
  color:#B9B9CA; border-radius:11px; padding:3px 10px; font-size:11px; }
QPushButton#chipBtn:hover { background:#2A2A38; }
QPushButton#chipBtn:checked { background:#3A2C6E; border-color:#8B5CF6;
  color:#FFFFFF; }
#pwBanner { background:#2B2214; border-bottom:1px solid #4A3A1A; }
QLabel#statusBadge { background:#1E1E28; border:1px solid #34344A;
  border-radius:10px; color:#B9B9CA; font-size:11px; padding:3px 10px; }
QSplitter#mainSplitter::handle { background:#1B1B22; }
QSplitter#mainSplitter::handle:hover { background:#8B5CF6; }
QSplitter#mainSplitter::handle:pressed { background:#A78BFA; }
QPushButton#pwBannerBtn { background:transparent; border:none;
  color:#FBBF24; font-size:12px; text-align:left; padding:5px 8px; }
QPushButton#pwBannerBtn:hover { color:#FDE68A; }
#listPane { background:#141418; border-right:1px solid #22222B; }
QPushButton#segmentBtn { background:#1C1C24; border:1px solid #2E2E3A;
  color:#A9A9BC; border-radius:9px; padding:5px 10px; font-size:12px; }
QPushButton#segmentBtn:checked { background:#3A2C6E; border-color:#8B5CF6;
  color:#FFFFFF; font-weight:600; }
QLabel#countLabel { color:#7C7C90; font-size:11px; background:transparent; }
QPushButton#cleanupBanner { background:#1D2633; border:1px solid #2E4258;
  color:#9CC7F5; border-radius:10px; padding:7px 10px; text-align:left;
  font-size:12px; }
QPushButton#cleanupBanner:hover { background:#233045; }
#folderTree { background:#16161B; border:none; color:#C9C9D8;
  font-size:12px; outline:0; }
#folderTree::item { height:28px; border-radius:7px; padding:0 4px; }
#folderTree::item:hover { background:#22222C; }
#folderTree::item:selected { background:#352A66; color:#FFFFFF; }
QScrollBar:vertical { background:transparent; width:8px; margin:2px; }
QScrollBar::handle:vertical { background:#34343F; border-radius:4px;
  min-height:30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
QMenu { background:#1C1C24; border:1px solid #34344A; padding:4px; }
QMenu::item { color:#DADAE6; padding:6px 18px; border-radius:6px; }
QMenu::item:selected { background:#3A2C6E; }
)QSS");
}

}  // namespace theme
