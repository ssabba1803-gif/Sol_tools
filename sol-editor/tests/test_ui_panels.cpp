#include <QApplication>
#include <QFile>
#include <QMenu>
#include <QShortcut>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>

#include "core/Settings.h"
#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "core/ToolboxLink.h"
#include "editor/ToolboxMenu.h"
#include "ui/FileTree.h"
#include "ui/MainWindow.h"
#include "ui/ShortcutsPanel.h"
#include "ui/TabBar.h"
#include "ui/TitleBar.h"

namespace {
QShortcut* findShortcut(QObject* root, const QKeySequence& seq)
{
    for (QShortcut* sc : root->findChildren<QShortcut*>()) {
        if (sc->key() == seq) {
            return sc;
        }
    }
    return nullptr;
}
bool writeSmall(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(data) == data.size();
}
}  // namespace

class TestUiPanels : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup(); void f1AndRebind();
    void toggleTreeAndClickOpen(); void toolboxMenu();
};

void TestUiPanels::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}

void TestUiPanels::cleanup()
{
    resetActionKeys();
    Settings::setToolboxPath(QString());
}

void TestUiPanels::f1AndRebind()
{
    MainWindow win; win.resize(1200, 760); win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    QShortcut* f1 = findShortcut(&win, QKeySequence(QStringLiteral("F1")));
    QVERIFY(f1 != nullptr);
    QVERIFY(QMetaObject::invokeMethod(f1, "activated"));
    QTRY_VERIFY_WITH_TIMEOUT(win.shortcutsPanel()->isVisible(), 2000);
    QCOMPARE(win.shortcutsPanel()->list()->topLevelItemCount(),
             shortcutActions().size());
    win.shortcutsPanel()->beginCapture(Action::OpenFile);
    QTest::keyClick(win.shortcutsPanel(), Qt::Key_L, Qt::ControlModifier);
    QCOMPARE(actionKey(Action::OpenFile),
             QKeySequence(QStringLiteral("Ctrl+L")));
    QVERIFY(findShortcut(&win, QKeySequence(QStringLiteral("Ctrl+L")))
            != nullptr);
    QVERIFY(findShortcut(&win, QKeySequence(QStringLiteral("Ctrl+O")))
            == nullptr);
    win.shortcutsPanel()->closePanel();
    QVERIFY(!win.shortcutsPanel()->isVisible());
}

void TestUiPanels::toggleTreeAndClickOpen()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QVERIFY(writeSmall(dir.filePath(QStringLiteral("a.v")),
                       QByteArray("module a;\nendmodule\n")));
    MainWindow win; win.resize(1200, 760); win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.openFolder(dir.path());
    QTRY_VERIFY_WITH_TIMEOUT(win.tree()->topLevelItemCount() >= 1, 3000);
    QVERIFY(win.tree()->isVisible());
    QShortcut* toggle =
        findShortcut(&win, actionKey(Action::ToggleTree));
    QVERIFY(toggle != nullptr);
    QVERIFY(QMetaObject::invokeMethod(toggle, "activated"));
    QVERIFY(!win.tree()->isVisible());
    QVERIFY(QMetaObject::invokeMethod(toggle, "activated"));
    QVERIFY(win.tree()->isVisible());
    QTreeWidgetItem* item = win.tree()->topLevelItem(0);
    QTest::mouseClick(win.tree()->viewport(), Qt::LeftButton, {},
                      win.tree()->visualItemRect(item).center());
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
}

void TestUiPanels::toolboxMenu()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString vfile = dir.filePath(QStringLiteral("top.v"));
    QVERIFY(writeSmall(vfile, QByteArray("module top;\nendmodule\n")));
    Settings::setToolboxPath(QStringLiteral("/nonexistent/verilog_toolbox"));
    if (!resolveToolboxExecutable().isEmpty()) {
        QSKIP("verilog_toolbox is present on PATH");
    }
    QMenu menu;
    QString message;
    addToolboxMenuItems(&menu, vfile, &menu,
                        [&message](const QString& m) { message = m; });
    QMenu* sub = nullptr;
    QAction* cfg = nullptr;
    for (QAction* act : menu.actions()) {
        if (act->menu() && act->text() == QStringLiteral("verilog-toolbox")) {
            sub = act->menu();
        }
        if (act->text().contains(QStringLiteral("경로 설정"))) {
            cfg = act;
        }
    }
    QVERIFY(sub != nullptr);
    QVERIFY(cfg != nullptr);
    QCOMPARE(sub->actions().size(), 3);
    QCOMPARE(sub->actions().at(0)->text(), QStringLiteral("Port Ext"));
    QCOMPARE(sub->actions().at(1)->text(), QStringLiteral("Top Gen"));
    QCOMPARE(sub->actions().at(2)->text(), QStringLiteral("APB Demux"));
    sub->actions().at(0)->trigger();
    QVERIFY(message.contains(QStringLiteral("찾을 수 없어요")));
    QMenu plain;
    addToolboxMenuItems(&plain, dir.filePath(QStringLiteral("x.txt")),
                        &plain, [](const QString&) {});
    bool hasSub = false;
    for (QAction* act : plain.actions()) {
        if (act->menu()) {
            hasSub = true;
        }
    }
    QVERIFY(!hasSub);
}

QTEST_MAIN(TestUiPanels)
#include "test_ui_panels.moc"
