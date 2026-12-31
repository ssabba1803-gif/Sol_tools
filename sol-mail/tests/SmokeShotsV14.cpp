#include <QApplication>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <iostream>

#include "Check.h"
#include "SmokeShots.h"
#include "ui/AttachmentPanel.h"
#include "ui/MailListView.h"
#include "ui/MailPopupWindow.h"
#include "ui/MailPreview.h"
#include "ui/MailTextBrowser.h"
#include "ui/MainWindow.h"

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

QPoint rowCenter(MailListView* lv, int row) {
  return lv->visualItemRect(lv->item(row)).center();
}

}  // namespace

// v1.4 captures: multi-selection badge, right-click menu, 첨부 전체 저장
// (button, saved notice) in the preview and the double-click window.
int v14Shots(MainWindow& w, qint64 importantId, const QString& outDir) {
  failures = 0;
  MailListView* lv = w.listView();
  QLabel* count = w.findChild<QLabel*>(QStringLiteral("countLabel"));
  expect(count != nullptr, "count label");
  // 1) Multi selection -> "N통 선택됨" in the list header.
  int picked = 0;
  for (int i = 0; i < lv->count() && picked < 3; ++i) {
    if (lv->item(i)->data(listroles::HeaderRole).toBool()) {
      continue;
    }
    lv->item(i)->setSelected(true);
    ++picked;
  }
  pump(120);
  expect(lv->selectedCount() == 3, "3 selected");
  expect(count->text() == QStringLiteral("3통 선택됨"), "selected count text");
  w.grab().save(outDir + QStringLiteral("/13_multi_select.png"));
  // 2) Right-click menu on the selection.
  int target = -1;
  for (int i = 0; i < lv->count(); ++i) {
    if (!lv->item(i)->data(listroles::HeaderRole).toBool()) {
      target = i;
      break;
    }
  }
  expect(target >= 0, "clickable row");
  QMetaObject::invokeMethod(&w, "onListContextMenu", Qt::DirectConnection,
                            Q_ARG(QPoint, rowCenter(lv, target)));
  pump(150);
  QMenu* menu = w.listMenu();
  expect(menu != nullptr, "context menu created");
  expect(menu && menu->actions().size() >= 7, "context menu actions");
  if (menu) {
    // Offscreen CI cannot pop up a menu window: render it as a pixmap.
    menu->ensurePolished();
    menu->adjustSize();
    const QPixmap shot = menu->grab();
    expect(!shot.isNull(), "context menu rendered");
    shot.save(outDir + QStringLiteral("/14_context_menu.png"));
    menu->close();
  }
  pump(80);
  // 3) 첨부 전체 저장 button next to the attachment chips.
  lv->selectMail(importantId);
  pump(200);
  AttachmentPanel* panel = w.preview()->attachmentPanel();
  panel->setDownloadDir(outDir + QStringLiteral("/downloads"));
  expect(panel->saveAllButton()->isVisible(), "save-all button visible");
  expect(panel->saveAllButton()->text() == QStringLiteral("전체 저장"),
         "save-all button text");
  const QRect panelRect(panel->mapTo(&w, QPoint(0, 0)), panel->size());
  w.grab(panelRect).save(outDir + QStringLiteral("/15_attach_save_all.png"));
  panel->saveAllButton()->click();
  pump(150);
  expect(panel->noticeLabel()->isVisible(), "saved notice visible");
  expect(panel->noticeLabel()->text().contains(QStringLiteral("4개 저장됨")),
         "saved 4 attachments");
  const QRect noticeRect(panel->mapTo(&w, QPoint(0, 0)), panel->size());
  MailPreview* pv = w.preview();
  const QRect pvRect(pv->mapTo(&w, QPoint(0, 0)),
                     QSize(pv->width(), 430));
  w.grab(pvRect).save(outDir + QStringLiteral("/16_attach_saved_notice.png"));
  // 4) The same button in the double-click mail window.
  QMetaObject::invokeMethod(&w, "onMailActivated", Q_ARG(qint64, importantId));
  pump(250);
  MailPopupWindow* popup = w.popup();
  expect(popup != nullptr && popup->isVisible(), "popup opened");
  if (popup) {
    AttachmentPanel* pp = popup->preview()->attachmentPanel();
    pp->setDownloadDir(outDir + QStringLiteral("/downloads"));
    expect(pp->saveAllButton()->isVisible(), "popup save-all visible");
    popup->grab().save(outDir + QStringLiteral("/17_popup_save_all.png"));
    popup->close();
    pump(80);
  }
  return failures;
}

}  // namespace smokeutil
