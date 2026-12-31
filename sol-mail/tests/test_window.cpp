#include <QApplication>
#include <QFile>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>

#include "Check.h"
#include "WindowFixture.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"
#include "ui/Theme.h"

using namespace winfix;

int runWindowCleanupChecks(const QString& dataDir);
int runWindowUiChecks(MainWindow& w, qint64 mailId, const QString& dataDir);
int runWindowSelectChecks(MainWindow& w);
int runWindowOrganizeChecks(MainWindow& w, const QString& dataDir);
int runWindowSaveAllChecks(MainWindow& w, const QString& dataDir);

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  app.setStyleSheet(theme::appStyle());
  QTemporaryDir tmp;
  const WindowIds ids = prepareData(tmp.path());
  {
    MainWindow w(tmp.path());
    w.show();
    pump(150);
    CHECK(w.listMode() == ListMode::ByPriority);
    MailListView* lv = w.listView();
    CHECK(lv->sectionTitles().first() == QStringLiteral("🔴 지금 볼 것"));
    // Three sidebar groups in order: 서버 메일함 / AI 분류 / PST 편지함.
    CHECK(w.sidebar()->tree()->topLevelItemCount() == 3);
    CHECK(w.sidebar()->tree()->topLevelItem(0)->text(0) ==
          QStringLiteral("서버 메일함"));
    CHECK(w.sidebar()->tree()->topLevelItem(1)->text(0) ==
          QStringLiteral("AI 분류"));
    CHECK(w.sidebar()->tree()->topLevelItem(2)->text(0) ==
          QStringLiteral("PST 편지함"));
    CHECK(w.sidebar()->serverRoot()->childCount() >= 3);
    CHECK(w.sidebar()->aiRoot()->childCount() == 5);
    CHECK(w.sidebar()->pstRoot()->childCount() == 1);
    // 서버 메일함: 받은편지함 / 보낸편지함 / 지운편지함.
    CHECK(w.sidebar()->itemFor(QStringLiteral("folder:INBOX"))->text(1) ==
          QStringLiteral("3"));
    CHECK(w.sidebar()->itemFor(QStringLiteral("folder:Sent"))->text(1) ==
          QStringLiteral("1"));
    w.selectSidebarKey(QStringLiteral("folder:Deleted"));
    pump(60);
    CHECK(lv->selectableCount() == 1 && lv->currentMailId() == ids.deleted);
    CHECK(w.sidebar()->itemFor(QStringLiteral("folder:Deleted"))->text(1) ==
          QStringLiteral("1"));
    w.selectSidebarKey(QStringLiteral("all"));
    pump(60);
    CHECK(lv->selectableCount() == 5);

    // Sidebar filtering: Sent / priority / all.
    w.selectSidebarKey(QStringLiteral("folder:Sent"));
    pump(60);
    CHECK(lv->selectableCount() == 1);
    CHECK(lv->currentMailId() == ids.sent);
    w.selectSidebarKey(QStringLiteral("prio:0"));
    pump(60);
    CHECK(lv->selectableCount() == 1 && lv->currentMailId() == ids.now);
    w.selectSidebarKey(QStringLiteral("all"));
    pump(60);
    CHECK(lv->selectableCount() == 5);

    // Three header toggles: 날짜별 | 보낸사람별 | AI 추천별.
    const auto segs =
        w.findChildren<QPushButton*>(QStringLiteral("segmentBtn"));
    CHECK(segs.size() == 3);
    w.setListMode(ListMode::BySender);
    pump(60);
    CHECK(w.listMode() == ListMode::BySender);
    CHECK(lv->sectionTitles().size() >= 3);
    CHECK(lv->sectionTitles().first().contains(QStringLiteral("발신자")));
    CHECK(lv->sectionTitles().first().contains(QStringLiteral("1통")));

    // List mode toggle + QSettings persistence.
    w.setListMode(ListMode::ByDate);
    pump(60);
    CHECK(w.listMode() == ListMode::ByDate);
    CHECK(lv->sectionTitles().contains(QStringLiteral("오늘")));
    QFile ini(apppaths::settingsPath());
    CHECK(ini.open(QIODevice::ReadOnly));
    CHECK(ini.readAll().contains("listMode=date"));
    ini.close();

    // Quiet important badge: only Now mail triggers; reading clears it.
    w.clearBadge();
    w.hide();
    pump(40);
    const qint64 baseIcon = w.windowIcon().cacheKey();
    w.notifyImportantMail(ids.now, QStringLiteral("지금 볼 메일"));
    CHECK(w.hasImportantBadge());
    CHECK(w.windowIcon().cacheKey() != baseIcon);
    w.listView()->selectMail(ids.info);
    pump(60);
    CHECK(w.hasImportantBadge());  // other mail does not clear
    w.listView()->selectMail(ids.now);
    pump(60);
    CHECK(!w.hasImportantBadge());
    CHECK(w.windowIcon().cacheKey() == baseIcon);
    w.show();
    pump(80);

    // Reading a mail dims it (읽은 메일 어둡게): read_at is persisted.
    CHECK(w.db()->getMail(ids.now).row.isRead);
    CHECK(!w.db()->getMail(ids.fresh).row.isRead);
    w.selectSidebarKey(QStringLiteral("folder:INBOX"));
    pump(60);
    w.listView()->selectMail(ids.fresh);
    pump(60);
    CHECK(w.db()->getMail(ids.fresh).row.isRead);
    w.selectSidebarKey(QStringLiteral("all"));
    pump(60);

    runWindowUiChecks(w, ids.info, tmp.path());
    runWindowSelectChecks(w);
    runWindowOrganizeChecks(w, tmp.path());
    runWindowSaveAllChecks(w, tmp.path());

    // Drawer has 3 tabs and opens.
    w.showDrawer(true);
    pump(60);
    CHECK(w.drawer()->isVisible() && w.drawer()->tabCount() == 3);
    w.drawer()->setTab(2);
    CHECK(w.drawer()->tab() == 2);
    w.showDrawer(false);
    pump(30);
  }

  // Restart remembers last list mode (date) from QSettings.
  {
    MainWindow w2(tmp.path());
    w2.show();
    pump(100);
    CHECK(w2.listMode() == ListMode::ByDate);
    w2.setListMode(ListMode::ByPriority);
    pump(40);
    CHECK(w2.listMode() == ListMode::ByPriority);
    runWindowCleanupChecks(tmp.path());
  }
  return finishTest("sol_window_tests");}
