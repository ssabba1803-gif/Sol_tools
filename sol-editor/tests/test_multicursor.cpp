#include <QClipboard>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QTest>
#include <QTextBlock>
#include "editor/EditorWidget.h"
namespace {
QPoint pointFor(EditorWidget& ed, int line, int col)
{
    const QTextBlock blk = ed.document()->findBlockByNumber(line);
    QTextCursor c(ed.document());
    c.setPosition(blk.position()
                  + qMin(col, int(blk.text().size())));
    return ed.cursorRect(c).center();
}
void setup(EditorWidget& ed, const QString& text)
{
    ed.resize(800, 520);
    ed.show();
    ed.setLoadedText(text, false, TextEncoding::Utf8);
    QCoreApplication::processEvents();
}
}  // namespace
class TestMultiCursor : public QObject {
    Q_OBJECT
private slots:
    void mouseMiddleDrag();
    void altShiftDragAndClick();
    void clampsShortLines();
    void undoAndEscape();
    void clipboardOps();
    void arrowsAndHomeEnd();
    void largeBlock();
};
void TestMultiCursor::mouseMiddleDrag()
{
    EditorWidget ed; setup(ed, QStringLiteral("aaaa\nbbbb\ncccc\ndddd\n"));
    QTest::mousePress(ed.viewport(), Qt::MiddleButton, Qt::NoModifier,
                      pointFor(ed, 0, 2));
    QTest::mouseMove(ed.viewport(), pointFor(ed, 2, 2));
    QTest::mouseRelease(ed.viewport(), Qt::MiddleButton, Qt::NoModifier,
                        pointFor(ed, 2, 2));
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::keyClicks(&ed, QStringLiteral("X"));
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("aaXaa\nbbXbb\nccXcc\ndddd\n"));
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::keyClick(&ed, Qt::Key_Backspace);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("aaaa\nbbbb\ncccc\ndddd\n"));
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::keyClick(&ed, Qt::Key_Escape);
    QCOMPARE(ed.multiCursorCount(), 1);
    QVERIFY(!ed.hasMultiCursor());
}
void TestMultiCursor::altShiftDragAndClick()
{
    EditorWidget ed; setup(ed, QStringLiteral("one\ntwo\nthree\nfour\n"));
    const auto mods = Qt::AltModifier | Qt::ShiftModifier;
    QTest::mousePress(ed.viewport(), Qt::LeftButton, mods,
                      pointFor(ed, 1, 1));
    QTest::mouseMove(ed.viewport(), pointFor(ed, 3, 1));
    QTest::mouseRelease(ed.viewport(), Qt::LeftButton, mods,
                        pointFor(ed, 3, 1));
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::mouseClick(ed.viewport(), Qt::LeftButton, Qt::NoModifier,
                      pointFor(ed, 0, 0));
    QCOMPARE(ed.multiCursorCount(), 1);
}
void TestMultiCursor::clampsShortLines()
{
    EditorWidget ed; setup(ed, QStringLiteral("longline\nxy\n\nzzzzz\n"));
    ed.selectColumnBlock(0, 4, 3);
    QCOMPARE(ed.multiCursorCount(), 4);
    QTest::keyClicks(&ed, QStringLiteral("!"));
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("long!line\nxy!\n!\nzzzz!z\n"));
    QTest::keyClick(&ed, Qt::Key_Backspace);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("longline\nxy\n\nzzzzz\n"));
}
void TestMultiCursor::undoAndEscape()
{
    EditorWidget ed; setup(ed, QStringLiteral("a1\nb2\nc3\n"));
    ed.selectColumnBlock(0, 1, 2);
    QTest::keyClicks(&ed, QStringLiteral("Z"));
    QCOMPARE(ed.toPlainText(), QStringLiteral("aZ1\nbZ2\ncZ3\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("a1\nb2\nc3\n"));
}
void TestMultiCursor::clipboardOps()
{
    EditorWidget ed; setup(ed, QStringLiteral("a1\nb2\nc3\n"));
    ed.selectColumnBlock(0, 0, 1);
    QTest::keyClick(&ed, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(QGuiApplication::clipboard()->text(),
             QStringLiteral("a1\nb2"));
    QTest::keyClick(&ed, Qt::Key_X, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("c3\n"));
    EditorWidget ed2; setup(ed2, QStringLiteral("l1\nl2\nl3\n"));
    ed2.selectColumnBlock(0, 0, 2);
    QGuiApplication::clipboard()->setText(QStringLiteral("X1\nX2\nX3\n"));
    QTest::keyClick(&ed2, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(ed2.toPlainText(), QStringLiteral("X1l1\nX2l2\nX3l3\n"));
    EditorWidget ed3; setup(ed3, QStringLiteral("ab\ncd\nef\n"));
    ed3.selectColumnBlock(0, 1, 2);
    QGuiApplication::clipboard()->setText(QStringLiteral("Z"));
    QTest::keyClick(&ed3, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(ed3.toPlainText(), QStringLiteral("aZb\ncZd\neZf\n"));
}
void TestMultiCursor::arrowsAndHomeEnd()
{
    EditorWidget ed; setup(ed, QStringLiteral("abc\ndef\nghi"));
    ed.selectColumnBlock(0, 1, 2);
    QTest::keyClick(&ed, Qt::Key_Right);
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::keyClick(&ed, Qt::Key_Home);
    QTest::keyClicks(&ed, QStringLiteral("#"));
    QCOMPARE(ed.toPlainText(), QStringLiteral("#abc\n#def\n#ghi"));
    QTest::keyClick(&ed, Qt::Key_End);
    QTest::keyClicks(&ed, QStringLiteral("$"));
    QCOMPARE(ed.toPlainText(), QStringLiteral("#abc$\n#def$\n#ghi$"));
}
void TestMultiCursor::largeBlock()
{
    QString text;
    text.reserve(10000 * 20);
    for (int i = 0; i < 10000; ++i) {
        text += QStringLiteral("    wire sig%1;\n").arg(i % 100);
    }
    EditorWidget ed;
    setup(ed, text);
    QElapsedTimer t;
    t.start();
    ed.selectColumnBlock(0, 4, 9999);
    const qint64 selectMs = t.elapsed();
    QCOMPARE(ed.multiCursorCount(), 10000);
    QTest::keyClicks(&ed, QStringLiteral("X"));
    const qint64 editMs = t.elapsed();
    QVERIFY(ed.toPlainText().startsWith(QStringLiteral("    Xwire")));
    QVERIFY(selectMs < 300);
    QVERIFY2(editMs < 4000,
             qPrintable(QStringLiteral("edit too slow %1").arg(editMs)));
}
QTEST_MAIN(TestMultiCursor)
#include "test_multicursor.moc"
