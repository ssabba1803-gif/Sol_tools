#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include "core/Settings.h"
#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "ui/MainWindow.h"
#include "ui/TabBar.h"
#include "ui/TitleBar.h"
namespace {
bool writeBytes(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(data) == data.size();
}
}  // namespace
class TestUiRedTeam : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void brandingAndLayout();
    void binaryInlineAndSaveBlocked();
    void missingAndPermission();
};
void TestUiRedTeam::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestUiRedTeam::brandingAndLayout()
{
    MainWindow win;
    win.resize(1280, 800);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    QCOMPARE(win.windowTitle(), QStringLiteral("Sol Editor"));
    QVERIFY(!Theme::appIcon().isNull());
    QVERIFY(!Theme::appIcon().availableSizes().isEmpty());
    QVERIFY(!qApp->windowIcon().isNull());
    QVERIFY(win.findChild<QWidget*>(QStringLiteral("statusBar"))
            == nullptr);
    QVERIFY(win.findChild<QWidget*>(QStringLiteral("toolBar")) == nullptr);
    QVERIFY(win.titleBar() != nullptr);
    QVERIFY(win.titleBar()->height() <= 40);
    QCOMPARE(win.tabBar()->parentWidget(), win.titleBar());
    QVERIFY(!win.titleBar()->isVisible());  // full-bleed until a tab exists
    auto* capsule = win.findChild<QWidget*>(QStringLiteral("titleCapsule"));
    QVERIFY(capsule != nullptr);
    auto* menuBtn =
        capsule->findChild<QToolButton*>(QStringLiteral("menuBtn"));
    QVERIFY(menuBtn != nullptr);
    QCOMPARE(capsule->findChildren<QToolButton*>(
                 QStringLiteral("winBtn")).size(), 2);
    QVERIFY(capsule->findChild<QToolButton*>(
                QStringLiteral("winClose")) != nullptr);
    auto* dragStrip =
        win.findChild<QWidget*>(QStringLiteral("windowDragStrip"));
    QVERIFY(dragStrip != nullptr);
    QCOMPARE(QString::fromLatin1(Theme::kLineNumber),
             QStringLiteral("#4B4D59"));
    QCOMPARE(QString::fromLatin1(Theme::kComment),
             QStringLiteral("#636775"));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString file = dir.filePath(QStringLiteral("a.v"));
    QVERIFY(writeBytes(file, QByteArray("module a;\nendmodule\n")));
    win.openFileAsync(file);
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
    QTRY_VERIFY_WITH_TIMEOUT(win.currentView() != nullptr, 2000);
    auto* pathLabel =
        win.titleBar()->findChild<QLabel*>(QStringLiteral("pathLabel"));
    QVERIFY(pathLabel != nullptr);
    QCOMPARE(pathLabel->toolTip(), file);
    QVERIFY(pathLabel->text().endsWith(QStringLiteral("a.v")));
    QCOMPARE(win.tabBar()->count(), 1);
    QVERIFY(win.titleBar()->isVisible());
}
void TestUiRedTeam::binaryInlineAndSaveBlocked()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString ppt = dir.filePath(QStringLiteral("deck.pptx"));
    const QByteArray original("PK\x03\x04\x00\x00data", 10);
    QVERIFY(writeBytes(ppt, original));
    MainWindow win;
    win.resize(1100, 700);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.openFileAsync(ppt);
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
    CodeView* view = win.currentView();
    QVERIFY(view != nullptr);
    EditorWidget* ed = view->editor();
    QVERIFY(ed->isBinary());
    QVERIFY(ed->toPlainText().isEmpty());
    QVERIFY(ed->isReadOnly());
    QVERIFY(ed->binaryMessage().contains(QStringLiteral("바이너리")));
    QVERIFY(ed->binaryMessage().contains(QStringLiteral(".pptx")));
    QVERIFY(QApplication::activeModalWidget() == nullptr);
    QVERIFY(!win.saveView(view));
    QFile f(ppt);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QCOMPARE(f.readAll(), original);
    f.close();
    const QString nul = dir.filePath(QStringLiteral("raw.v"));
    QVERIFY(writeBytes(nul, QByteArray("ab\0cd", 5)));
    win.openFileAsync(nul);
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 2, 3000);
    QVERIFY(win.currentView()->editor()->isBinary());
    QVERIFY(win.currentView()->editor()->binaryMessage().contains(
        QStringLiteral("바이너리")));
    QVERIFY(QApplication::activeModalWidget() == nullptr);
}
void TestUiRedTeam::missingAndPermission()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow win;
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.openFileAsync(dir.filePath(QStringLiteral("nope.v")));
    QTest::qWait(300);
    QCOMPARE(win.tabCount(), 0);
    QVERIFY(QApplication::activeModalWidget() == nullptr);
#ifdef Q_OS_UNIX
    const QString locked = dir.filePath(QStringLiteral("locked.v"));
    QVERIFY(writeBytes(locked, QByteArray("wire a;\n")));
    QFile::setPermissions(locked, QFileDevice::Permissions());
    win.openFileAsync(locked);
    QTest::qWait(300);
    QFile::setPermissions(locked, QFileDevice::ReadOwner
                          | QFileDevice::WriteOwner);
    QCOMPARE(win.tabCount(), 0);
    QVERIFY(QApplication::activeModalWidget() == nullptr);
#else
    QSKIP("POSIX file permissions do not block reads on Windows");
#endif
}
QTEST_MAIN(TestUiRedTeam)
#include "test_ui_redteam.moc"
