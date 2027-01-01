#include <QPushButton>
#include <QRect>
#include <QTest>

#include "AiChatUiUtil.h"
#include "Check.h"
#include "WindowFixture.h"
#include "ui/MailListFlag.h"
#include "ui/MailListView.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"

using namespace winfix;

// One-click flag: preview toggle + row star + Ctrl+G + 고정 / 안 읽음 chips.
int runFlagUiChecks(MainWindow& w, const WindowIds& ids) {
  w.listView()->selectMail(ids.now);
  pump(60);
  w.preview()->flagButton()->click();
  pump(40);
  CHECK(w.db()->getMail(ids.now).row.flagged);
  CHECK(w.preview()->flagged());
  CHECK(aichatui::flagRole(w.listView(), ids.now));

  MailListView* lv = w.listView();
  const int infoRow = aichatui::rowFor(lv, ids.info);
  CHECK(infoRow >= 0);
  const QRect boxRect =
      lv->visualItemRect(lv->item(infoRow)).adjusted(2, 2, -2, -2);
  QTest::mouseClick(lv->viewport(), Qt::LeftButton, Qt::NoModifier,
                    mailflag::hitRect(boxRect).center());
  pump(60);
  CHECK(w.db()->getMail(ids.info).row.flagged);
  CHECK(!w.db()->getMail(ids.info).row.isRead);
  CHECK(lv->currentMailId() == ids.now);

  // Ctrl+G toggles every selected mail (ids.now is currently flagged).
  w.activateWindow();
  pump(30);
  QTest::keyClick(&w, Qt::Key_G, Qt::ControlModifier);
  pump(60);
  CHECK(!w.db()->getMail(ids.now).row.flagged);
  CHECK(!aichatui::flagRole(lv, ids.now));
  QTest::keyClick(&w, Qt::Key_G, Qt::ControlModifier);
  pump(60);
  CHECK(w.db()->getMail(ids.now).row.flagged);
  CHECK(aichatui::flagRole(lv, ids.now));

  QPushButton* fixChip = aichatui::chipByText(w, QStringLiteral("고정"));
  CHECK(fixChip != nullptr);
  fixChip->click();
  pump(60);
  CHECK(lv->selectableCount() == 2);
  fixChip->click();
  pump(60);
  CHECK(lv->selectableCount() == 5);

  QPushButton* unreadChip = aichatui::chipByText(w, QStringLiteral("안 읽음"));
  CHECK(unreadChip != nullptr);
  unreadChip->click();
  pump(60);
  // The auto-selected unread row turns read on open, so the list keeps the
  // 4 rows loaded for the filter while the DB count drops to 3.
  CHECK(lv->selectableCount() == 4);
  CHECK(w.db()->countUnread() == 3);
  unreadChip->click();
  pump(60);
  CHECK(lv->selectableCount() == 5);

  // Preview flag button mirrors the DB state (ids.info was flagged above).
  w.listView()->selectMail(ids.info);
  pump(60);
  CHECK(w.preview()->flagButton()->isChecked());
  CHECK(w.preview()->flagButton()->text().contains(QStringLiteral("고정됨")));
  // Toggling from the preview button clears it again.
  w.preview()->flagButton()->click();
  pump(40);
  CHECK(!w.db()->getMail(ids.info).row.flagged);
  CHECK(!w.preview()->flagged());
  return 0;
}
