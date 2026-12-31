#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QSplitter>

#include "Check.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MailPopupWindow.h"
#include "ui/MailPreview.h"
#include "core/AppSettings.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

// Double-click window + drag-resizable panes + slimmer search box.
int runWindowUiChecks(MainWindow& w, qint64 mailId, const QString& dataDir) {
  MailListView* lv = w.listView();
  QMetaObject::invokeMethod(&w, "onMailActivated", Q_ARG(qint64, mailId));
  pump(120);
  MailPopupWindow* popup = w.popup();
  CHECK(popup != nullptr);
  CHECK(popup->isVisible());
  CHECK(popup->titleLabel()->text() == QStringLiteral("참고 공지"));
  CHECK(popup->preview()->browser() != nullptr);
  popup->close();
  pump(60);
  CHECK(w.splitter() != nullptr && w.splitter()->count() == 3);
  CHECK(w.splitter()->widget(0) ==
        static_cast<QWidget*>(w.sidebar()));
  CHECK(w.splitter()->widget(2) == static_cast<QWidget*>(w.preview()));
  CHECK(!w.splitter()->childrenCollapsible());
  const auto edits = w.findChildren<QLineEdit*>(QStringLiteral("searchBox"));
  CHECK(edits.size() == 1 && edits.first()->maximumWidth() <= 360);
  const QList<int> sizes = w.splitter()->sizes();
  CHECK(sizes.size() == 3 && sizes.at(1) >= 250);
  w.resize(1500, 900);
  pump(60);
  w.splitter()->setSizes({260, 420, 700});
  pump(60);
  const QList<int> moved = w.splitter()->sizes();
  CHECK(moved.at(0) >= 255 && moved.at(1) >= 415);
  Q_UNUSED(lv);
  // 연결 OK: settings are saved at once and the same message appears in the
  // main status badge and the 계정 tab.
  AppSettings s = w.settings();
  s.sourceKind = QStringLiteral("eml");
  s.emlFolder = dataDir;
  w.showDrawer(true);  // loads m_settings into the drawer
  w.drawer()->load(s);  // then fill it with the eml settings under test
  w.drawer()->setTab(0);
  QMetaObject::invokeMethod(&w, "onTestAccount");
  pump(150);
  CHECK(w.statusBadge() != nullptr && w.statusBadge()->isVisible());
  CHECK(w.statusBadge()->text().contains(QStringLiteral("연결 OK")));
  CHECK(w.drawer()->accountStatusLabel()->text().contains(
      QStringLiteral("연결 OK")));
  w.showDrawer(false);
  return g_failures;
}
