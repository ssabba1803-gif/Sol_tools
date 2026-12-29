#include <QTest>
#include <QTextBlock>
#include <QTextCursor>
#include "core/Shortcuts.h"
#include "editor/EditorWidget.h"
namespace {
void setup(EditorWidget& ed, const QString& text)
{
    ed.resize(800, 520);
    ed.show();
    ed.setLoadedText(text, false, TextEncoding::Utf8);
    QCoreApplication::processEvents();
}
void putCursor(EditorWidget& ed, int line, int col)
{
    const QTextBlock blk = ed.document()->findBlockByNumber(line);
    QTextCursor c(ed.document());
    c.setPosition(blk.position() + qMin(col, int(blk.text().size())));
    ed.setTextCursor(c);
}
void selectBlocks(EditorWidget& ed, int l1, int c1, int l2, int c2)
{
    const QTextBlock b1 = ed.document()->findBlockByNumber(l1);
    const QTextBlock b2 = ed.document()->findBlockByNumber(l2);
    QTextCursor c(ed.document());
    c.setPosition(b1.position() + c1);
    c.setPosition(b2.position() + c2, QTextCursor::KeepAnchor);
    ed.setTextCursor(c);
}
const Qt::KeyboardModifier kCtrlAltKey = Qt::ControlModifier;
}  // namespace
class TestCursorKeys : public QObject {
    Q_OBJECT
private slots:
    void init();
    void cleanup();
    void ctrlAltDownTwiceTypes();
    void ctrlAltUpAddsAbove();
    void moveLineDownUp();
    void moveLineUndo();
    void moveSelectionBlock();
};
void TestCursorKeys::init()
{
    resetActionKeys();
}
void TestCursorKeys::cleanup()
{
    resetActionKeys();
}
void TestCursorKeys::ctrlAltDownTwiceTypes()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("aaa\nbbb\nccc\ndddd\n"));
    putCursor(ed, 0, 1);
    const Qt::KeyboardModifiers mods =
        Qt::ControlModifier | Qt::AltModifier;
    QTest::keyClick(&ed, Qt::Key_Down, mods);
    QCOMPARE(ed.multiCursorCount(), 2);
    QTest::keyClick(&ed, Qt::Key_Down, mods);
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::keyClicks(&ed, QStringLiteral("X"));
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("aXaa\nbXbb\ncXcc\ndddd\n"));
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::keyClick(&ed, Qt::Key_Escape);
    QCOMPARE(ed.multiCursorCount(), 1);
    QVERIFY(!ed.hasMultiCursor());
    QTest::keyClicks(&ed, QStringLiteral("Z"));
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("aXaa\nbXbb\ncXZcc\ndddd\n"));
    Q_UNUSED(kCtrlAltKey);
}
void TestCursorKeys::ctrlAltUpAddsAbove()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("one\ntwo\nthree\nfour\n"));
    putCursor(ed, 3, 1);
    const Qt::KeyboardModifiers mods =
        Qt::ControlModifier | Qt::AltModifier;
    QTest::keyClick(&ed, Qt::Key_Up, mods);
    QTest::keyClick(&ed, Qt::Key_Up, mods);
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::keyClicks(&ed, QStringLiteral("Y"));
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("one\ntYwo\ntYhree\nfYour\n"));
    QTest::keyClick(&ed, Qt::Key_Escape);
    QCOMPARE(ed.multiCursorCount(), 1);
}
void TestCursorKeys::moveLineDownUp()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("one\ntwo\nthree\n"));
    putCursor(ed, 0, 2);
    QTest::keyClick(&ed, Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("two\none\nthree\n"));
    QCOMPARE(ed.cursorLine(), 1);
    QTest::keyClick(&ed, Qt::Key_Up, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\nthree\n"));
    QCOMPARE(ed.cursorLine(), 0);
}
void TestCursorKeys::moveLineUndo()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("one\ntwo\nthree\n"));
    putCursor(ed, 1, 0);
    QTest::keyClick(&ed, Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\nthree\ntwo\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\nthree\n"));
}
void TestCursorKeys::moveSelectionBlock()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("a\nb\nc\nd\n"));
    selectBlocks(ed, 1, 0, 2, 1);
    QTest::keyClick(&ed, Qt::Key_Up, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("b\nc\na\nd\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("a\nb\nc\nd\n"));
    selectBlocks(ed, 0, 0, 1, 1);
    QTest::keyClick(&ed, Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("c\na\nb\nd\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("a\nb\nc\nd\n"));
}
QTEST_MAIN(TestCursorKeys)
#include "test_cursor_keys.moc"
