#include "ui/Theme.h"

namespace theme {

QString mailStyle() {
  return QStringLiteral(R"QSS(
#previewPane, #previewPane QWidget { background:#1A1A20; }
#previewHeader { background:#1A1A20; border-bottom:1px solid #25252E; }
QLabel#previewSubject { color:#F2F2FA; font-size:17px; font-weight:700;
  background:transparent; }
QLabel#previewMeta { color:#9A9AAA; font-size:12px; background:transparent; }
QLabel#previewTo { color:#7E7E92; font-size:11px; background:transparent; }
#prioPill { border-radius:10px; padding:3px 10px; font-size:11px;
  background:#262632; color:#C9C9DA; }
#prioPill[prio="0"] { background:#3A1B1B; color:#FCA5A5; }
#prioPill[prio="1"] { background:#352B12; color:#FCD34D; }
#prioPill[prio="2"] { background:#23232C; color:#B9B9CA; }
#tagChip { background:#2A2350; color:#C4B5FD; border-radius:9px;
  padding:2px 9px; font-size:11px; }
#summaryBox { background:#221F35; border:1px solid #3A3360;
  border-radius:10px; }
#summaryText { color:#DDD6FE; font-size:12px; background:transparent; }
QPushButton#ghostBtn { background:#20202A; border:1px solid #30303E;
  color:#C3C3D4; border-radius:9px; padding:4px 10px; font-size:11px; }
QPushButton#ghostBtn:hover { background:#2A2A3A; color:#FFFFFF; }
QTextBrowser#previewBrowser { background:#18181B; color:#E4E4EE;
  border:none; padding:16px; font-size:13px; }
QTextBrowser#previewBrowser[light="true"] { background:#FFFFFF;
  color:#111111; }
#attachPanel { background:#16161B; border-top:1px solid #25252E; }
QWidget#attachChips { background:#16161B; }
QLabel#attachTitle { color:#9A9AAA; font-size:11px; background:transparent; }
QPushButton#attachChip { background:#1E1E27; border:1px solid #2E2E3A;
  color:#D0D0DE; border-radius:9px; padding:3px 7px; font-size:11px;
  text-align:left; }
QPushButton#attachChip:hover { background:#2A2A3A; border-color:#8B5CF6; }
QPlainTextEdit#attachText { background:#121217; color:#CFCFDB; border:none;
  border-radius:8px; padding:6px; font-size:11px;
  font-family:"Consolas","Noto Sans Mono CJK KR",monospace; }
QPushButton#attachSaveBtn { background:#2A2350; border:1px solid #6D4FD8;
  color:#D9CCFF; border-radius:9px; padding:3px 10px; font-size:11px; }
QPushButton#attachSaveBtn:hover { background:#3A2C6E; color:#FFFFFF; }
QPushButton#attachSaveBtn:disabled { background:#1C1C24; border-color:#2E2E3A;
  color:#5C5C6E; }
QLabel#attachNotice { color:#B9A7FF; font-size:11px; background:transparent; }
QPushButton#attachOpenBtn { background:#20202A; border:1px solid #30303E;
  color:#C3C3D4; border-radius:8px; padding:2px 8px; font-size:11px; }
QPushButton#attachOpenBtn:hover { background:#2A2A3A; color:#FFFFFF; }
QLabel#attachImage { background:#121217; border-radius:8px; }
#mailPopup { background:#141418; }
#popupBar { background:#18181C; border-bottom:1px solid #23232C; }
QLabel#popupTitle { color:#E4E4EE; font-size:12px; font-weight:600;
  background:transparent; }
QPlainTextEdit#chatLog { background:#121217; color:#DDD6FE; border:none;
  border-radius:8px; padding:6px; font-size:11px;
  font-family:"Arial Narrow","Pretendard","Malgun Gothic",sans-serif; }
QDialog { background:#18181B; }
QListWidget { background:transparent; border:none; }
)QSS");
}

}  // namespace theme
