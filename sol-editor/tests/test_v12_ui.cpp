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
class TestV12Ui : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void diffViewEntryAndModes();
    void diffViewLiveReload();
};
void TestV12Ui::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestV12Ui::diffViewEntryAndModes()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString a = dir.filePath(QStringLiteral("a.v"));
    const QString b = dir.filePath(QStringLiteral("b.v"));
    QVERIFY(writeText(a, QStringLiteral("A\nB\nC\nD\nE\n")));
    QVERIFY(writeText(b, QStringLiteral("A\nX\nB\nD\nY\nE\n")));
    MainWindow win;
    win.resize(1200, 760);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    DiffView* dv = win.diffView();
    QVERIFY(dv != nullptr);
    QVERIFY(win.openDiff(a, b));
    QVERIFY(dv->isVisible());
    QVERIFY(win.currentView() == nullptr);
    QCOMPARE(dv->leftPane()->toPlainText(),
             QStringLiteral("A\nB\nC\nD\nE\n"));
    QVERIFY(dv->leftPane()->isReadOnly());
    QCOMPARE(dv->mode(), DiffMode::Smart);
    QCOMPARE(dv->diffCount(), 3);
    QVERIFY(dv->badgeLabel()->text().contains(QStringLiteral("차이")));
    dv->setMode(DiffMode::LineFixed);
    QCOMPARE(dv->diffCount(), 2);
    dv->setMode(DiffMode::Smart);
    QCOMPARE(dv->diffCount(), 3);
    dv->gotoNextDiff(true);
    QCOMPARE(dv->currentBlock(), 0);
    dv->gotoNextDiff(true);
    QCOMPARE(dv->currentBlock(), 1);
    dv->gotoNextDiff(true);
    QCOMPARE(dv->currentBlock(), 2);
    dv->gotoNextDiff(true);
    QCOMPARE(dv->currentBlock(), 0);
    const QString c = dir.filePath(QStringLiteral("c.v"));
    const QString d = dir.filePath(QStringLiteral("d.v"));
    QVERIFY(writeText(c, QStringLiteral("wire  a = b;\n")));
    QVERIFY(writeText(d, QStringLiteral("wire a = b;\n")));
    QVERIFY(win.openDiff(c, d));
    QCOMPARE(dv->diffCount(), 1);
    dv->setIgnoreWs(true);
    QCOMPARE(dv->diffCount(), 0);
    QVERIFY(dv->badgeLabel()->text().contains(QStringLiteral("차이 없음")));
    dv->setIgnoreWs(false);
    win.setCompareBase(c);
    win.openFileAsync(d);
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
    win.openCompare();
    QTRY_VERIFY(dv->isVisible());
    QCOMPARE(dv->leftPath(), QFileInfo(c).absoluteFilePath());
    QCOMPARE(dv->rightPath(), QFileInfo(d).absoluteFilePath());
    win.closeDiff();
    QVERIFY(win.currentView() != nullptr);
    QVERIFY(dv->button(QStringLiteral("diffPrevBtn")) != nullptr);
    QVERIFY(dv->button(QStringLiteral("diffNextBtn")) != nullptr);
    QVERIFY(dv->button(QStringLiteral("diffWsBtn")) != nullptr);
    QVERIFY(dv->button(QStringLiteral("diffFixedBtn")) != nullptr);
    QVERIFY(dv->button(QStringLiteral("diffSmartBtn")) != nullptr);
    QVERIFY(dv->button(QStringLiteral("diffLiveBtn")) != nullptr);
    QVERIFY(dv->button(QStringLiteral("diffCloseBtn")) != nullptr);
    QVERIFY(!win.openDiff(a, a));
    QVERIFY(!win.openDiff(a, dir.filePath(QStringLiteral("no.v"))));
}
void TestV12Ui::diffViewLiveReload()
{
    QTemporaryDir dir;
    QStringList la;
    QStringList lb;
    for (int i = 0; i < 120; ++i) {
        la << QStringLiteral("wire line_%1;").arg(i);
        lb << QStringLiteral("wire line_%1;").arg(i);
    }
    lb[10] = QStringLiteral("wire changed_10;");
    const QString a = dir.filePath(QStringLiteral("la.v"));
    const QString b = dir.filePath(QStringLiteral("lb.v"));
    QVERIFY(writeText(a, la.join(QLatin1Char('\n')) + QLatin1Char('\n')));
    QVERIFY(writeText(b, lb.join(QLatin1Char('\n')) + QLatin1Char('\n')));
    MainWindow win;
    win.resize(1200, 760);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    QVERIFY(win.openDiff(a, b));
    DiffView* dv = win.diffView();
    QCOMPARE(dv->diffCount(), 1);
    dv->leftPane()->verticalScrollBar()->setValue(40);
    QTest::qWait(40);
    QVERIFY(dv->rightPane()->verticalScrollBar()->value() >= 39);
    lb[80] = lb[80] + QStringLiteral(" // edited");
    QVERIFY(writeText(b, lb.join(QLatin1Char('\n')) + QLatin1Char('\n')));
    QTRY_VERIFY_WITH_TIMEOUT(dv->diffCount() == 2, 4000);
    QTRY_VERIFY_WITH_TIMEOUT(dv->rightPane()->toPlainText().contains(
        QStringLiteral("edited")), 2000);
    QTRY_COMPARE_WITH_TIMEOUT(
        dv->leftPane()->verticalScrollBar()->value(), 40, 2000);
    QTRY_COMPARE_WITH_TIMEOUT(
        dv->rightPane()->verticalScrollBar()->value(), 40, 2000);
    dv->setLiveEnabled(false);
    QVERIFY(!dv->liveEnabled());
    lb[81] = lb[81] + QStringLiteral(" // noLive");
    QVERIFY(writeText(b, lb.join(QLatin1Char('\n')) + QLatin1Char('\n')));
    QTest::qWait(600);
    QVERIFY(!dv->rightPane()->toPlainText().contains(
        QStringLiteral("noLive")));
    dv->setLiveEnabled(true);
    QTRY_VERIFY_WITH_TIMEOUT(dv->rightPane()->toPlainText().contains(
        QStringLiteral("noLive")), 4000);
}
QTEST_MAIN(TestV12Ui)
#include "test_v12_ui.moc"
