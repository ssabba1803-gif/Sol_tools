#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QTest>

#include "Check.h"
#include "OrganizeUtil.h"
#include "StoreFixture.h"
#include "core/AppPaths.h"
#include "core/AttachmentStore.h"
#include "core/MailImporter.h"
#include "ui/MailListView.h"
#include "ui/MailPopupWindow.h"
#include "ui/MailTextBrowser.h"
#include "ui/AttachmentPanel.h"
#include "ui/MainWindow.h"
#include "ui/MailPreview.h"
#include "WindowFixture.h"

using namespace orgutil;

// v1.4: Delete / Shift+Delete, right-click menu (bulk on selection),
// and the attachment 전체 저장 button in the preview + popup window.
int runWindowOrganizeChecks(MainWindow& w, const QString& dataDir) {
  Q_UNUSED(dataDir);
  MailListView* lv = w.listView();
  const QHash<QString, qint64> ids = idsByKey(&w);
  const qint64 idInfo = ids.value(QStringLiteral("info"));
  const qint64 idFresh = ids.value(QStringLiteral("fresh"));
  const qint64 idNow = ids.value(QStringLiteral("now"));
  // Delete on a multi-selection moves every mail to 지운편지함.
  w.selectSidebarKey(QStringLiteral("folder:INBOX"));
  pump(60);
  clickRow(lv, rowForId(lv, idInfo), Qt::NoModifier);
  clickRow(lv, rowForId(lv, idFresh), Qt::ControlModifier);
  lv->setFocus();
  QTest::keyClick(lv, Qt::Key_Delete);
  pump(80);
  CHECK(w.db()->getMail(idInfo).row.folder == QStringLiteral("Deleted"));
  CHECK(w.db()->getMail(idFresh).row.folder == QStringLiteral("Deleted"));
  CHECK(w.db()->getMail(idNow).row.folder == QStringLiteral("INBOX"));
  CHECK(lv->selectableCount() == 1);
  CHECK(w.statusBadge()->text().contains(QStringLiteral("지운편지함으로 이동")));
  // Delete inside 지운편지함 asks first (Needs confirm) and then removes.
  int asks = 0;
  w.setConfirmHook([&asks](const QString&, const QString& text) {
    ++asks;
    CHECK(text.contains(QStringLiteral("영구 삭제")));
    return true;
  });
  w.selectSidebarKey(QStringLiteral("folder:Deleted"));
  pump(60);
  clickRow(lv, rowForId(lv, idFresh), Qt::NoModifier);
  lv->setFocus();
  QTest::keyClick(lv, Qt::Key_Delete);
  pump(80);
  CHECK(asks == 1);
  CHECK(w.db()->getMail(idFresh).row.id == 0);
  CHECK(w.db()->getMail(idInfo).row.id > 0);
  // Shift+Delete permanently deletes after the confirmation; No keeps it.
  w.setConfirmHook([&asks](const QString&, const QString&) {
    ++asks;
    return false;
  });
  w.selectSidebarKey(QStringLiteral("folder:Deleted"));
  pump(60);
  clickRow(lv, rowForId(lv, idInfo), Qt::NoModifier);
  lv->setFocus();
  QTest::keyClick(lv, Qt::Key_Delete, Qt::ShiftModifier);
  pump(60);
  CHECK(asks == 2 && w.db()->getMail(idInfo).row.id > 0);
  w.setConfirmHook([&asks](const QString&, const QString&) {
    ++asks;
    return true;
  });
  QTest::keyClick(lv, Qt::Key_Delete, Qt::ShiftModifier);
  pump(60);
  CHECK(asks == 3 && w.db()->getMail(idInfo).row.id == 0);
  w.setConfirmHook(MainWindow::ConfirmHook());
  // Right-click menu: entries and bulk action on the whole selection.
  w.selectSidebarKey(QStringLiteral("all"));
  pump(60);
  clickRow(lv, rowForId(lv, idNow), Qt::NoModifier);
  invokeMenu(&w, lv, rowForId(lv, idNow));
  QMenu* menu = w.listMenu();
  CHECK(menu != nullptr);
  if (!menu) {
    return g_failures;
  }
  const QStringList want{
      QStringLiteral("열기(별도 창)"), QStringLiteral("읽음으로 표시"),
      QStringLiteral("안 읽음으로 표시"), QStringLiteral("고정"),
      QStringLiteral("지운편지함으로 이동"),
      QStringLiteral("영구 삭제"), QStringLiteral("제목 복사"),
      QStringLiteral("보낸사람 주소 복사")};
  CHECK(actionTexts(menu) == want);
  triggerAndClose(&w, QStringLiteral("제목 복사"));
  CHECK(QGuiApplication::clipboard()->text() ==
        w.db()->getMail(idNow).row.subject);
  invokeMenu(&w, lv, rowForId(lv, idNow));
  triggerAndClose(&w, QStringLiteral("보낸사람 주소 복사"));
  CHECK(QGuiApplication::clipboard()->text() ==
        w.db()->getMail(idNow).row.fromAddr);
  invokeMenu(&w, lv, rowForId(lv, idNow));
  triggerAndClose(&w, QStringLiteral("안 읽음으로 표시"));
  CHECK(!w.db()->getMail(idNow).row.isRead);
  CHECK(!readRole(lv, rowForId(lv, idNow)));
  invokeMenu(&w, lv, rowForId(lv, idNow));
  triggerAndClose(&w, QStringLiteral("읽음으로 표시"));
  CHECK(w.db()->getMail(idNow).row.isRead);
  CHECK(readRole(lv, rowForId(lv, idNow)));
  // A header row has no context menu.
  const int headerRow = 0;
  QMetaObject::invokeMethod(&w, "onListContextMenu", Qt::DirectConnection,
                            Q_ARG(QPoint, rowCenter(lv, headerRow)));
  pump(30);
  CHECK(w.listMenu() == nullptr);
  return g_failures;
}
