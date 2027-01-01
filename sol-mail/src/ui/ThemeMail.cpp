#include "ui/Theme.h"

namespace theme {

QString mailStyle() {
  return QStringLiteral(R"QSS(
#previewPane, #previewPane QWidget { background:#2B2B30; }
#previewHeader { background:#2B2B30; border-bottom:1px solid #3C3C46; }
QLabel#previewSubject { color:#F4F4FA; font-size:17px; font-weight:700;
  background:transparent; }
QLabel#previewMeta { color:#B8B8C6; font-size:12px; background:transparent; }
QLabel#previewTo { color:#9C9CB0; font-size:11px; background:transparent; }
#prioPill { border-radius:10px; padding:3px 10px; font-size:11px;
  background:#32323A; color:#C9C9D6; }
#prioPill[prio="0"] { background:#4A2323; color:#FCA5A5; }
#prioPill[prio="1"] { background:#453818; color:#FCD34D; }
#prioPill[prio="2"] { background:#2E2E34; color:#B8B8C6; }
#tagChip { background:#3A2C6E; color:#D6CBFF; border-radius:9px;
  padding:2px 9px; font-size:11px; }
#summaryBox { background:#2A2638; border:1px solid #4A3D82;
  border-radius:10px; }
#summaryText { color:#DDD6FE; font-size:12px; background:transparent; }
QPushButton#ghostBtn { background:#32323A; border:1px solid #3C3C46;
  color:#C9C9D6; border-radius:9px; padding:4px 10px; font-size:11px; }
QPushButton#ghostBtn:hover { background:#3A3A44; color:#FFFFFF; }
QPushButton#ghostBtn:checked { background:#3A2C6E; border-color:#8B5CF6;
  color:#FFFFFF; }
QTextBrowser#previewBrowser { background:#26262B; color:#ECECF2;
  border:none; padding:16px; font-size:13px; }
QTextBrowser#previewBrowser[light="true"] { background:#FFFFFF;
  color:#111111; }
#attachPanel { background:#2B2B30; border-top:1px solid #3C3C46; }
QWidget#attachChips { background:#2B2B30; }
QLabel#attachTitle { color:#B8B8C6; font-size:11px; background:transparent; }
QPushButton#attachChip { background:#32323A; border:1px solid #3C3C46;
  color:#D6D6E2; border-radius:9px; padding:3px 7px; font-size:11px;
  text-align:left; }
QPushButton#attachChip:hover { background:#3A3A44; border-color:#8B5CF6; }
QPlainTextEdit#attachText { background:#1F1F24; color:#D6D6E2; border:none;
  border-radius:8px; padding:6px; font-size:11px;
  font-family:"Consolas","Noto Sans Mono CJK KR",monospace; }
QPushButton#attachSaveBtn { background:#3A2C6E; border:1px solid #6D4FD8;
  color:#D9CCFF; border-radius:9px; padding:3px 10px; font-size:11px; }
QPushButton#attachSaveBtn:hover { background:#4A3A8A; color:#FFFFFF; }
QPushButton#attachSaveBtn:disabled { background:#2E2E34; border-color:#3C3C46;
  color:#6E6E80; }
QLabel#attachNotice { color:#C4B5FD; font-size:11px; background:transparent; }
QPushButton#attachOpenBtn { background:#32323A; border:1px solid #3C3C46;
  color:#C9C9D6; border-radius:8px; padding:2px 8px; font-size:11px; }
QPushButton#attachOpenBtn:hover { background:#3A3A44; color:#FFFFFF; }
QLabel#attachImage { background:#1F1F24; border-radius:8px; }
#mailPopup { background:#26262B; }
#popupBar { background:#2B2B30; border-bottom:1px solid #3C3C46; }
QLabel#popupTitle { color:#ECECF2; font-size:12px; font-weight:600;
  background:transparent; }
QPlainTextEdit#chatLog { background:#1F1F24; color:#DDD6FE; border:none;
  border-radius:8px; padding:6px; font-size:11px;
  font-family:"Arial Narrow","Pretendard","Malgun Gothic",sans-serif; }
QDialog { background:#2B2B30; }
QListWidget { background:transparent; border:none; }
QListWidget#mailList { background:#26262B; border:none; }
)QSS");
}

}  // namespace theme
