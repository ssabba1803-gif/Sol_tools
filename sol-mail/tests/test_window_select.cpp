#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTest>

#include "Check.h"
#include "OrganizeUtil.h"
#include "ui/MailListView.h"
#include "ui/MailPopupWindow.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"

using namespace orgutil;

// v1.4: ExtendedSelection (Ctrl+click, Shift+click, Ctrl+A), keyboard
// navigation (↑/↓/Home/End/PgUp/PgDn + Shift), Enter popup / Esc close,
// Ctrl+Q / Ctrl+U read toggle, Ctrl+F search focus, F5 refresh.
int runWindowSelectChecks(MainWindow& w) {
  MailListView* lv = w.listView();
  CHECK(lv->selectionMode() == QAbstractItemView::ExtendedSelection);
  if (lv->selectionMode() != QAbstractItemView::ExtendedSelection) {
    return g_failures;
  }
  w.selectSidebarKey(QStringLiteral("folder:INBOX"));
  pump(80);
  CHECK(lv->selectableCount() == 3);
  QLabel* count = w.findChild<QLabel*>(QStringLiteral("countLabel"));
  CHECK(count != nullptr);
  const QVector<qint64> order = orderedIds(lv);
  if (order.size() != 3 || !count) {
    return g_failures;
  }
  const qint64 at0 = order.at(0), at1 = order.at(1), at2 = order.at(2);
  const int r0 = rowForId(lv, at0);
  const int r2 = rowForId(lv, at2);
  // Plain click: single selection, preview follows, count shows as before.
  clickRow(lv, r0, Qt::NoModifier);
  pump(30);
  CHECK(lv->selectedCount() == 1 && lv->currentMailId() == at0);
  CHECK(w.preview()->detail().row.id == at0);
  CHECK(count->text() == w.countBase());
  // Ctrl+click toggles one row on and off; header shows "N통 선택됨".
  clickRow(lv, r2, Qt::ControlModifier);
  CHECK(lv->selectedCount() == 2);
  CHECK(lv->selectedMailIds().contains(at0));
  CHECK(lv->selectedMailIds().contains(at2));
  CHECK(count->text() == QStringLiteral("2통 선택됨"));
  clickRow(lv, r2, Qt::ControlModifier);
  CHECK(lv->selectedCount() == 1);
  CHECK(count->text() == w.countBase());
  // Shift+click selects the whole range, skipping section headers.
  clickRow(lv, r0, Qt::NoModifier);
  clickRow(lv, r2, Qt::ShiftModifier);
  CHECK(lv->selectedCount() == 3);
  CHECK(count->text() == QStringLiteral("3통 선택됨"));
  // Ctrl+A selects every mail in the current list (never a header).
  lv->clearSelection();
  QTest::keyClick(lv, Qt::Key_A, Qt::ControlModifier);
  pump(30);
  CHECK(lv->selectedCount() == 3);
  QVector<qint64> wantIds;
  wantIds << at0 << at1 << at2;
  CHECK(lv->selectedMailIds() == wantIds);
  // Arrow keys move current + preview; Home/End/PgUp/PgDn work as well.
  lv->setFocus();
  lv->selectMail(at0);
  pump(30);
  QTest::keyClick(lv, Qt::Key_Down);
  pump(30);
  CHECK(lv->currentMailId() == at1);
  CHECK(w.preview()->detail().row.id == at1);
  CHECK(lv->selectedCount() == 1);
  QTest::keyClick(lv, Qt::Key_Up);
  pump(30);
  CHECK(lv->currentMailId() == at0);
  QTest::keyClick(lv, Qt::Key_End);
  pump(30);
  CHECK(lv->currentMailId() == at2);
  QTest::keyClick(lv, Qt::Key_Home);
  pump(30);
  CHECK(lv->currentMailId() == at0);
  QTest::keyClick(lv, Qt::Key_PageDown);
  pump(30);
  CHECK(lv->currentMailId() == at2);
  QTest::keyClick(lv, Qt::Key_PageUp);
  pump(30);
  CHECK(lv->currentMailId() == at0);
  // Shift + arrows / Home / End / PgDn extend from the anchor.
  QTest::keyClick(lv, Qt::Key_Down, Qt::ShiftModifier);
  pump(30);
  CHECK(lv->selectedCount() == 2 && lv->currentMailId() == at1);
  QTest::keyClick(lv, Qt::Key_End, Qt::ShiftModifier);
  pump(30);
  CHECK(lv->selectedCount() == 3 && lv->currentMailId() == at2);
  QTest::keyClick(lv, Qt::Key_Home, Qt::ShiftModifier);
  pump(30);
  CHECK(lv->selectedCount() == 1 && lv->currentMailId() == at0);
  QTest::keyClick(lv, Qt::Key_PageDown, Qt::ShiftModifier);
  pump(30);
  CHECK(lv->selectedCount() == 3);
  // Enter opens the separate popup window, Esc closes it again.
  lv->selectMail(at0);
  pump(30);
  const QString subject = w.db()->getMail(at0).row.subject;
  QTest::keyClick(lv, Qt::Key_Return);
  pump(120);
  CHECK(w.popup() != nullptr && w.popup()->isVisible());
  CHECK(w.popup() && w.popup()->titleLabel()->text() == subject);
  if (w.popup()) {
    QTest::keyClick(w.popup(), Qt::Key_Escape);
    pump(80);
    CHECK(!w.popup()->isVisible());
  }
  // Ctrl+U (안 읽음) / Ctrl+Q (읽음) apply to the whole selection.
  QTest::keyClick(lv, Qt::Key_A, Qt::ControlModifier);
  pump(30);
  QTest::keyClick(lv, Qt::Key_U, Qt::ControlModifier);
  pump(50);
  CHECK(!w.db()->getMail(at0).row.isRead);
  CHECK(!w.db()->getMail(at1).row.isRead);
  CHECK(!w.db()->getMail(at2).row.isRead);
  CHECK(!readRole(lv, rowForId(lv, at0)));
  CHECK(w.statusBadge()->text().contains(QStringLiteral("안 읽음")));
  QTest::keyClick(lv, Qt::Key_Q, Qt::ControlModifier);
  pump(50);
  CHECK(w.db()->getMail(at0).row.isRead);
  CHECK(w.db()->getMail(at1).row.isRead);
  CHECK(w.db()->getMail(at2).row.isRead);
  CHECK(readRole(lv, rowForId(lv, at1)));
  CHECK(w.statusBadge()->text().contains(QStringLiteral("읽음")));
  // Ctrl+F moves focus to the search box; F5 refreshes/syncs.
  lv->setFocus();
  QTest::keyClick(lv, Qt::Key_F, Qt::ControlModifier);
  pump(30);
  auto* box = w.findChild<QLineEdit*>(QStringLiteral("searchBox"));
  CHECK(box != nullptr && w.focusWidget() == box);
  lv->setFocus();
  QTest::keyClick(lv, Qt::Key_F5);
  pump(80);
  CHECK(w.statusBadge()->text().contains(QStringLiteral("새로고침 완료")));
  CHECK(lv->selectableCount() == 3);
  lv->selectMail(at0);
  pump(20);
  return g_failures;
}
