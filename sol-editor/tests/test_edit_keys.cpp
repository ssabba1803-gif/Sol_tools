#include <QApplication>
#include <QClipboard>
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
void selectLines(EditorWidget& ed, int l1, int c1, int l2, int c2)
{
    const QTextBlock b1 = ed.document()->findBlockByNumber(l1);
    const QTextBlock b2 = ed.document()->findBlockByNumber(l2);
    QTextCursor c(ed.document());
    c.setPosition(b1.position() + c1);
    c.setPosition(b2.position() + c2, QTextCursor::KeepAnchor);
    ed.setTextCursor(c);
}
}  // namespace
class TestEditKeys : public QObject {
    Q_OBJECT
private slots:
    void init();
    void cleanup();
    void defaultsRegistered();
    void commentToggle();
    void duplicateLines();
    void deleteLineNoClipboard();
};
void TestEditKeys::init()
{
    resetActionKeys();
}
void TestEditKeys::cleanup()
{
    resetActionKeys();
}
void TestEditKeys::defaultsRegistered()
{
    QCOMPARE(actionKey(Action::ToggleComment),
             QKeySequence(QStringLiteral("Ctrl+/")));
    QCOMPARE(actionKey(Action::SelectNextOccurrence),
             QKeySequence(QStringLiteral("Ctrl+D")));
    QCOMPARE(actionKey(Action::DuplicateLineUp),
             QKeySequence(QStringLiteral("Shift+Alt+Up")));
    QCOMPARE(actionKey(Action::DuplicateLineDown),
             QKeySequence(QStringLiteral("Shift+Alt+Down")));
    QCOMPARE(actionKey(Action::DeleteLine),
             QKeySequence(QStringLiteral("Ctrl+Shift+K")));
    QCOMPARE(actionKey(Action::AddCursorDown),
             QKeySequence(QStringLiteral("Ctrl+Alt+Down")));
    QCOMPARE(actionKey(Action::MoveLineDown),
             QKeySequence(QStringLiteral("Alt+Down")));
}
void TestEditKeys::commentToggle()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("wire a;\n    wire b;\nwire c;\n"));
    putCursor(ed, 1, 6);
    QTest::keyClick(&ed, Qt::Key_Slash, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("wire a;\n    //wire b;\nwire c;\n"));
    QTest::keyClick(&ed, Qt::Key_Slash, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("wire a;\n    wire b;\nwire c;\n"));
    selectLines(ed, 0, 0, 1, 3);
    QTest::keyClick(&ed, Qt::Key_Slash, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("//wire a;\n    //wire b;\nwire c;\n"));
    QTest::keyClick(&ed, Qt::Key_Slash, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("wire a;\n    wire b;\nwire c;\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("//wire a;\n    //wire b;\nwire c;\n"));
}
void TestEditKeys::duplicateLines()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("one\ntwo\nthree\n"));
    putCursor(ed, 1, 1);
    QTest::keyClick(&ed, Qt::Key_Down,
                    Qt::ShiftModifier | Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\ntwo\nthree\n"));
    QCOMPARE(ed.cursorLine(), 2);
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\nthree\n"));
    putCursor(ed, 0, 1);
    QTest::keyClick(&ed, Qt::Key_Up, Qt::ShiftModifier | Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\none\ntwo\nthree\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    selectLines(ed, 0, 0, 1, 3);
    QTest::keyClick(&ed, Qt::Key_Down,
                    Qt::ShiftModifier | Qt::AltModifier);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("one\ntwo\none\ntwo\nthree\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\nthree\n"));
}
void TestEditKeys::deleteLineNoClipboard()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("one\ntwo\nthree\n"));
    QApplication::clipboard()->setText(QStringLiteral("sentinel"));
    putCursor(ed, 1, 1);
    QTest::keyClick(&ed, Qt::Key_K,
                    Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\nthree\n"));
    QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("sentinel"));
    QCOMPARE(ed.cursorLine(), 1);
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\nthree\n"));
    selectLines(ed, 0, 0, 1, 1);
    QTest::keyClick(&ed, Qt::Key_K,
                    Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("three\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\nthree\n"));
    putCursor(ed, 2, 0);
    QTest::keyClick(&ed, Qt::Key_K,
                    Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\n"));
    QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("one\ntwo\nthree\n"));
}
QTEST_MAIN(TestEditKeys)
#include "test_edit_keys.moc"
