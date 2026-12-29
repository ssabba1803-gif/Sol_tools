#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextCursor>
#include "core/Shortcuts.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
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
void putCursor(EditorWidget& ed, int line, int col)
{
    const QTextBlock blk = ed.document()->findBlockByNumber(line);
    QTextCursor c(ed.document());
    c.setPosition(blk.position() + qMin(col, int(blk.text().size())));
    ed.setTextCursor(c);
}
}  // namespace
class TestV12Nav : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void f12AndHistory();
};
void TestV12Nav::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestV12Nav::f12AndHistory()
{
    QTemporaryDir dir;
    const QString sub = dir.filePath(QStringLiteral("sub.v"));
    const QString top = dir.filePath(QStringLiteral("top.v"));
    QVERIFY(writeText(sub, QStringLiteral(
        "module sub_ala (\n  input clk,\n  input rstn\n);\nendmodule\n")));
    QVERIFY(writeText(top, QStringLiteral(
        "`define USE_FPGA 1\n"
        "module top (input clk, input rstn1);\n"
        "  wire sig_used;\n"
        "  localparam W = 8;\n"
        "  sub_ala u_ala (\n"
        "    .clk (clk),\n"
        "    .rstn (rstn1)\n"
        "  );\n"
        "  assign sig_used = clk;\n"
        "`ifdef USE_FPGA\n"
        "  wire fpga_only;\n"
        "`endif\n"
        "endmodule\n")));
    MainWindow win;
    win.resize(1200, 760);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    win.openFolder(dir.path());
    QTRY_VERIFY_WITH_TIMEOUT(win.hasProjectIndex(), 4000);
    win.openFileAsync(top);
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 1, 3000);
    EditorWidget* ed = win.currentView()->editor();
    putCursor(*ed, 8, 15);
    QTest::keyClick(ed, Qt::Key_F12);
    QCOMPARE(ed->cursorLine(), 2);
    QCOMPARE(ed->textCursor().selectedText(), QStringLiteral("sig_used"));
    putCursor(*ed, 9, 10);
    QTest::keyClick(ed, Qt::Key_F12);
    QCOMPARE(ed->cursorLine(), 0);
    QCOMPARE(ed->textCursor().selectedText(), QStringLiteral("USE_FPGA"));
    putCursor(*ed, 4, 3);
    QTest::keyClick(ed, Qt::Key_F12);
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), 2, 3000);
    QTRY_VERIFY_WITH_TIMEOUT(
        win.currentView()
            && win.currentView()->editor()->filePath()
                == QFileInfo(sub).absoluteFilePath(),
        3000);
    EditorWidget* subEd = win.currentView()->editor();
    QTRY_VERIFY_WITH_TIMEOUT(
        subEd->textCursor().selectedText() == QStringLiteral("sub_ala"),
        2000);
    QCOMPARE(subEd->cursorLine(), 0);
    win.navigateBack();
    QTRY_VERIFY_WITH_TIMEOUT(
        win.currentView()
            && win.currentView()->editor()->filePath()
                == QFileInfo(top).absoluteFilePath(),
        2000);
    EditorWidget* topEd = win.currentView()->editor();
    QTRY_COMPARE_WITH_TIMEOUT(topEd->cursorLine(), 4, 1500);
    win.navigateForward();
    QTRY_VERIFY_WITH_TIMEOUT(
        win.currentView()->editor()->filePath()
            == QFileInfo(sub).absoluteFilePath(),
        2000);
    QTRY_COMPARE_WITH_TIMEOUT(win.currentView()->editor()->cursorLine(), 0,
                              1500);
}
QTEST_MAIN(TestV12Nav)
#include "test_v12_nav.moc"
