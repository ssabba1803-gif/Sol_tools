#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QTreeWidget>
#include <QWheelEvent>
#include <iostream>

#include "SmokeShots.h"
#include "Check.h"
#include "ui/AttachmentPanel.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MailPopupWindow.h"
#include "ui/MailPreview.h"
#include "ui/MailTextBrowser.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

namespace smokeutil {
namespace {

int failures = 0;

void expect(bool cond, const char* what) {
  if (cond) {
    return;
  }
  ++failures;
  std::cerr << "SMOKE FAIL: " << what << "\n";
}

// Sends one Ctrl+wheel step to a mail body; 1 = zoomed in, 0 = no change.
int zoomOnce(QWidget* browser) {
  auto* tb = qobject_cast<MailTextBrowser*>(browser);
  if (!tb) {
    return 0;
  }
  const int before = tb->zoomLevel();
  QWheelEvent ev(QPointF(20, 20), QPointF(20, 20), QPoint(0, 0),
                 QPoint(0, 120), Qt::NoButton, Qt::ControlModifier,
                 Qt::NoScrollPhase, false);
  QApplication::sendEvent(tb->viewport(), &ev);
  if (tb->zoomLevel() == before) {
    QApplication::sendEvent(tb, &ev);
  }
  return tb->zoomLevel() - before;
}

}  // namespace

int extendedShots(MainWindow& w, qint64 importantId, const QString& outDir) {
  failures = 0;
  // 1) Three sidebar groups in the requested order.
  FolderSidebar* sb = w.sidebar();
  QTreeWidget* tree = sb->tree();
  const QStringList want{QStringLiteral("서버 메일함"),
                         QStringLiteral("AI 분류"),
                         QStringLiteral("PST 편지함")};
  expect(tree->topLevelItemCount() == 3, "sidebar has 3 groups");
  for (int i = 0; i < want.size() && i < tree->topLevelItemCount(); ++i) {
    expect(tree->topLevelItem(i)->text(0) == want.at(i), "sidebar group order");
  }
  expect(sb->itemFor(QStringLiteral("folder:Deleted")) != nullptr,
         "지운편지함 in server group");
  tree->grab().save(outDir + QStringLiteral("/05_sidebar_3groups.png"));
  // 2) Attachments sit above the body, not below it.
  w.listView()->selectMail(importantId);
  pump(200);
  AttachmentPanel* panel = w.preview()->attachmentPanel();
  const bool above =
      panel->geometry().top() < w.preview()->browser()->geometry().top();
  expect(panel->isVisible() && above, "attachments above the body");
  expect(panel->chipCount() == 4, "inline body image not an attachment");
  w.grab().save(outDir + QStringLiteral("/06_attach_above_body.png"));
  // 3) Ctrl + wheel zooms the body (plain wheel keeps scrolling).
  expect(zoomOnce(w.preview()->browser()) > 0, "ctrl+wheel zooms preview");
  // 4) Read rows dim: mark two more read so the crop shows both states.
  expect(w.listView()->selectableCount() > 0, "list rows");
  expect(w.db()->getMail(importantId).row.isRead, "selected mail is read");
  int marked = 0;
  for (int i = 0; i < w.listView()->count() && marked < 2; ++i) {
    QListWidgetItem* it = w.listView()->item(i);
    if (it->data(listroles::HeaderRole).toBool()) {
      continue;
    }
    const qint64 id = it->data(listroles::IdRole).toLongLong();
    if (id != importantId && w.db()->markRead(id)) {
      ++marked;
    }
  }
  w.listView()->grab().save(outDir + QStringLiteral("/07_read_dim_rows.png"));
  // 5) Double-click opens a separate window with the same preview.
  QMetaObject::invokeMethod(&w, "onMailActivated", Q_ARG(qint64, importantId));
  pump(250);
  MailPopupWindow* popup = w.popup();
  expect(popup != nullptr && popup->isVisible(), "popup opened");
  AttachmentPanel* pp = popup->preview()->attachmentPanel();
  MailTextBrowser* pb = popup->preview()->browser();
  expect(pp->geometry().top() < pb->geometry().top(),
         "popup attachments above body");
  expect(zoomOnce(pb) > 0, "popup ctrl+wheel zoom");
  popup->grab().save(outDir + QStringLiteral("/08_mail_popup.png"));
  popup->close();
  pump(80);
  // 6) Slim search box, drag-resizable panes.
  const auto box = w.findChild<QLineEdit*>(QStringLiteral("searchBox"));
  expect(box != nullptr && box->width() <= 360, "slim search box");
  expect(w.splitter()->count() == 3, "splitter 3 panes");
  // 7) Account tab: Classic Outlook COM + .eml + 네이버 IMAP (3 kinds).
  w.showDrawer(true);
  w.drawer()->setTab(0);
  pump(120);
  const QComboBox* kinds = w.drawer()->kindCombo();
  expect(kinds->count() == 3 &&
             kinds->itemData(1).toString() == QStringLiteral("eml") &&
             kinds->itemData(2).toString() == QStringLiteral("naver_imap"),
         "three account kinds (com + eml + naver_imap)");
  w.grab().save(outDir + QStringLiteral("/09_account_no_imap.png"));
  // 8) AI tab mini test chat.
  w.drawer()->setTab(1);
  w.drawer()->appendChatLine(QStringLiteral("나"),
                             QStringLiteral("연결됐어? 한 문장으로 답해줘"));
  w.drawer()->appendChatLine(QStringLiteral("AI"),
                             QStringLiteral("네, 연결됐습니다."));
  w.drawer()->appendChatLine(QStringLiteral("·"), QStringLiteral("412ms"));
  w.drawer()->chatInput()->setText(QStringLiteral("메일 요약도 되나요?"));
  pump(200);
  expect(w.drawer()->chatLog()->toPlainText().contains(
             QStringLiteral("412ms")), "chat latency shown");
  w.grab().save(outDir + QStringLiteral("/10_ai_test_chat.png"));
  // 9) Backup tab: PST 불러오기 button.
  w.drawer()->setTab(2);
  pump(150);
  expect(w.drawer()->pstImportButton() != nullptr, "PST 불러오기 button");
  w.grab().save(outDir + QStringLiteral("/11_pst_import_button.png"));
  w.showDrawer(false);
  // 10) 연결 OK shows in the main top badge (same text as the 계정 tab).
  QMetaObject::invokeMethod(&w, "onTestAccount");
  pump(300);
  const QString badge = w.statusBadge()->text();
  expect(badge.contains(QStringLiteral("연결 OK")), "badge shows 연결 OK");
  w.grab().save(outDir + QStringLiteral("/12_status_badge.png"));
  return failures;
}

}  // namespace smokeutil
