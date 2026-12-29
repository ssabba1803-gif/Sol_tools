#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QScrollBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include "core/SessionStore.h"
#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "ui/FileTree.h"
#include "ui/MainWindow.h"
class TestSessionExtra : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void garbageSessionIgnored();
};
void TestSessionExtra::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestSessionExtra::garbageSessionIgnored()
{
    QTemporaryDir dir;
    QSettings bad(dir.filePath(QStringLiteral("bad.ini")),
                  QSettings::IniFormat);
    bad.setValue(QStringLiteral("session/v12"),
                 QStringLiteral("not json {{{"));
    MainWindow win;
    win.resize(1000, 700);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.restoreSessionFrom(bad);
    QTest::qWait(300);
    QCOMPARE(win.tabCount(), 0);
    QVERIFY(win.currentView() == nullptr);
}
QTEST_MAIN(TestSessionExtra)
#include "test_v12_session_extra.moc"
