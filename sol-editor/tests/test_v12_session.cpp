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
namespace {
bool writeText(const QString& path, const QString& text)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(text.toUtf8()) == text.toUtf8().size();
}
int tabIndexOf(MainWindow& w, const QString& path)
{
    for (int i = 0; i < w.tabCount(); ++i) {
        if (w.viewAt(i) && w.viewAt(i)->editor()->filePath() == path) {
            return i;
        }
    }
    return -1;
}
}  // namespace
class TestV12Session : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void saveAndRestore();
    void missingFileSkipped();
};
void TestV12Session::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestV12Session::saveAndRestore()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString a = dir.filePath(QStringLiteral("a.v"));
    const QString b = dir.filePath(QStringLiteral("b.v"));
    const QString iniPath = dir.filePath(QStringLiteral("s.ini"));
    QStringList la;
    for (int i = 0; i < 400; ++i) {
        la << QStringLiteral("wire l%1;").arg(i);
    }
    QVERIFY(writeText(a, la.join(QLatin1Char('\n')) + QLatin1Char('\n')));
    QVERIFY(writeText(b, QStringLiteral("module b;\nendmodule\n")));
    QSettings ini(iniPath, QSettings::IniFormat);
    {
        MainWindow win;
        win.resize(1100, 720);
        win.show();
        QVERIFY(QTest::qWaitForWindowExposed(&win));
        win.openFolder(dir.path());
        win.openFileAsync(a);
        QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
        win.openFileAsync(b);
        QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 2, 3000);
        win.activateTab(0);
        EditorWidget* ed = win.currentView()->editor();
        ed->selectRange(12, 3, 0);
        ed->setBookmarks({ 2, 12 });
        ed->verticalScrollBar()->setValue(6);
        win.activateTab(1);
        QTRY_VERIFY_WITH_TIMEOUT(
            win.currentView()
                && win.currentView()->editor()->filePath()
                    == QFileInfo(b).absoluteFilePath(),
            2000);
        win.saveSessionTo(ini);
        const SessionState saved = win.collectSession();
        QCOMPARE(saved.tabs.size(), 2);
        QCOMPARE(saved.activeTab, 1);
        QCOMPARE(saved.folder, dir.path());
    }
    MainWindow win2;
    win2.resize(1100, 720);
    win2.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win2));
    win2.restoreSessionFrom(ini);
    QTRY_COMPARE_WITH_TIMEOUT(win2.tabCount(), 2, 5000);
    QTRY_VERIFY_WITH_TIMEOUT(
        win2.currentView()
            && win2.currentView()->editor()->filePath()
                == QFileInfo(b).absoluteFilePath(),
        3000);
    QCOMPARE(win2.tree()->rootFolder(), dir.path());
    const int idxA = tabIndexOf(win2, QFileInfo(a).absoluteFilePath());
    QVERIFY(idxA >= 0);
    win2.activateTab(idxA);
    EditorWidget* ed2 = win2.currentView()->editor();
    QCOMPARE(ed2->bookmarks(), QVector<int>({ 2, 12 }));
    QTRY_COMPARE_WITH_TIMEOUT(ed2->cursorLine(), 12, 2000);
    QCOMPARE(ed2->cursorColumn(), 3);
    QTRY_COMPARE_WITH_TIMEOUT(
        ed2->verticalScrollBar()->value(), 6, 2000);
}
void TestV12Session::missingFileSkipped()
{
    QTemporaryDir dir;
    const QString a = dir.filePath(QStringLiteral("keep.v"));
    QVERIFY(writeText(a, QStringLiteral("wire keep;\n")));
    SessionState st;
    SessionTab ta;
    ta.path = QFileInfo(a).absoluteFilePath();
    ta.cursorLine = 0;
    ta.bookmarks = { 0 };
    SessionTab gone;
    gone.path = dir.filePath(QStringLiteral("gone.v"));
    st.tabs = { ta, gone };
    st.activeTab = 0;
    QSettings ini(dir.filePath(QStringLiteral("m.ini")),
                  QSettings::IniFormat);
    ini.setValue(QStringLiteral("session/v12"),
                 QString::fromUtf8(SessionStore::toJson(st)));
    MainWindow win;
    win.resize(1000, 700);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.restoreSessionFrom(ini);
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 5000);
    QTest::qWait(400);
    QCOMPARE(win.tabCount(), 1);
    QCOMPARE(win.currentView()->editor()->filePath(),
             QFileInfo(a).absoluteFilePath());
}
QTEST_MAIN(TestV12Session)
#include "test_v12_session.moc"
