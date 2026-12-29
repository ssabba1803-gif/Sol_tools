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
void putCursor(EditorWidget& ed, int line, int col)
{
    const QTextBlock blk = ed.document()->findBlockByNumber(line);
    QTextCursor c(ed.document());
    c.setPosition(blk.position() + qMin(col, int(blk.text().size())));
    ed.setTextCursor(c);
}
}  // namespace
class TestHoverUi : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void bookmarksAndHover();
};
void TestHoverUi::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}
void TestHoverUi::bookmarksAndHover()
{
    EditorWidget ed;
    ed.resize(800, 520);
    ed.show();
    ed.setLoadedText(QStringLiteral("a\nb\nc\nd\ne\n"), false,
                     TextEncoding::Utf8);
    QCoreApplication::processEvents();
    putCursor(ed, 2, 0);
    QTest::keyClick(&ed, Qt::Key_F2, Qt::ControlModifier);
    QCOMPARE(ed.bookmarks(), QVector<int>({ 2 }));
    QVERIFY(ed.isBookmarked(2));
    putCursor(ed, 4, 0);
    QTest::keyClick(&ed, Qt::Key_F2, Qt::ControlModifier);
    QCOMPARE(ed.bookmarks(), QVector<int>({ 2, 4 }));
    putCursor(ed, 0, 0);
    QTest::keyClick(&ed, Qt::Key_F2);
    QCOMPARE(ed.cursorLine(), 2);
    QTest::keyClick(&ed, Qt::Key_F2);
    QCOMPARE(ed.cursorLine(), 4);
    QTest::keyClick(&ed, Qt::Key_F2);
    QCOMPARE(ed.cursorLine(), 2);
    QTest::keyClick(&ed, Qt::Key_F2, Qt::ShiftModifier);
    QCOMPARE(ed.cursorLine(), 4);
    QTest::keyClick(&ed, Qt::Key_F2, Qt::ControlModifier);
    QCOMPARE(ed.bookmarks(), QVector<int>({ 2 }));
    ed.setLoadedText(QStringLiteral(
        "localparam DATA_W = 8 * 4;\n"
        "wire [31:12] addr;\n"
        "assign x = 16'h1F40;\n"
        "module sub (input rstn);\n"
        "endmodule\n"
        "module top;\n"
        "sub u_sub (\n"
        "  .rstn (r1)\n"
        ");\n"
        "endmodule\n"), false, TextEncoding::Utf8);
    QCoreApplication::processEvents();
    ed.showHoverAt(0, 11);
    QVERIFY(ed.hoverVisible());
    QVERIFY(ed.hoverText().contains(QStringLiteral("32 (0x20)")));
    ed.showHoverAt(1, 8);
    QVERIFY(ed.hoverText().contains(QStringLiteral("20 bits")));
    ed.showHoverAt(2, 14);
    QVERIFY(ed.hoverText().contains(QStringLiteral("8000")));
    QVERIFY(ed.hoverText().contains(QStringLiteral("0x1F40")));
    ed.showHoverAt(7, 3);
    QVERIFY(ed.hoverText().contains(QStringLiteral("input [0:0] rstn")));
    ed.showHoverAt(0, 0);
    QVERIFY(!ed.hoverVisible());
    ed.showHoverAt(0, 11);
    QVERIFY(ed.hoverVisible());
    ed.hideHover();
    QVERIFY(!ed.hoverVisible());
}
QTEST_MAIN(TestHoverUi)
#include "test_v12_hover_ui.moc"
