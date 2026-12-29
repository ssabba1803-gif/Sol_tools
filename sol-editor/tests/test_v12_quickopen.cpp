#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "ui/DiffView.h"
#include "ui/MainWindow.h"
#include "ui/QuickOpenPanel.h"
namespace {
bool writeText(const QString& path, const QString& text)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(text.toUtf8()) == text.toUtf8().size();
}
}  // namespace
class TestQuickopen : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void quickOpenPanel();
};
void TestQuickopen::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestQuickopen::quickOpenPanel()
{
    QTemporaryDir dir;
    QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("sub")));
    QVERIFY(writeText(dir.filePath(QStringLiteral("alpha.v")),
                      QStringLiteral("module alpha;\n")));
    QVERIFY(writeText(dir.filePath(QStringLiteral("sub/top_v2.v")),
                      QStringLiteral("module top;\n")));
    QVERIFY(writeText(dir.filePath(QStringLiteral("sub/top_v1.v")),
                      QStringLiteral("module top;\n")));
    QVERIFY(writeText(dir.filePath(QStringLiteral("logo.png")),
                      QStringLiteral("x")));
    MainWindow win;
    win.resize(1200, 760);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.openFolder(dir.path());
    win.openQuickOpen();
    QuickOpenPanel* p = win.quickOpenPanel();
    QVERIFY(p->isVisible());
    QTRY_COMPARE_WITH_TIMEOUT(p->resultCount(), 4, 4000);
    p->field()->setText(QStringLiteral("topv2"));
    QTRY_COMPARE_WITH_TIMEOUT(p->resultCount(), 1, 1000);
    const QString target =
        QFileInfo(dir.filePath(QStringLiteral("sub/top_v2.v")))
            .absoluteFilePath();
    QCOMPARE(p->pathAt(0), target);
    QTest::keyClick(p->field(), Qt::Key_Return);
    QVERIFY(!p->isVisible());
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
    QTRY_VERIFY_WITH_TIMEOUT(
        win.currentView()
            && win.currentView()->editor()->filePath() == target,
        2000);
    win.openQuickOpen();
    QVERIFY(p->isVisible());
    QTest::keyClick(p->field(), Qt::Key_Escape);
    QVERIFY(!p->isVisible());
    win.openQuickOpen();
    QVERIFY(p->isVisible());
    p->field()->setText(QStringLiteral("png"));
    QTRY_COMPARE_WITH_TIMEOUT(p->resultCount(), 1, 1000);
    QVERIFY(p->pathAt(0).endsWith(QStringLiteral("logo.png")));
    p->field()->setText(QStringLiteral("zzzz"));
    QTRY_COMPARE_WITH_TIMEOUT(p->resultCount(), 0, 1000);
    p->closePanel();
    QVERIFY(!p->isVisible());
}
QTEST_MAIN(TestQuickopen)
#include "test_v12_quickopen.moc"
