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
const Qt::KeyboardModifier kCtrlAltKey = Qt::ControlModifier;
}  // namespace
class TestCursorExtra : public QObject {
    Q_OBJECT
private slots:
    void init(); void cleanup();
    void clampsAndNoops();
    void rebindable();
};

void TestCursorExtra::init()
{
    resetActionKeys();
}

void TestCursorExtra::cleanup()
{
    resetActionKeys();
}

void TestCursorExtra::clampsAndNoops()
{
    EditorWidget ed;
    setup(ed, QStringLiteral("a\nb\nc\nd"));
    putCursor(ed, 0, 0);
    QTest::keyClick(&ed, Qt::Key_Up, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("a\nb\nc\nd"));
    putCursor(ed, 3, 0);
    QTest::keyClick(&ed, Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("a\nb\nc\nd"));
    putCursor(ed, 0, 0);
    const Qt::KeyboardModifiers mods =
        Qt::ControlModifier | Qt::AltModifier;
    QTest::keyClick(&ed, Qt::Key_Up, mods);
    QCOMPARE(ed.multiCursorCount(), 1);
    putCursor(ed, 3, 0);
    QTest::keyClick(&ed, Qt::Key_Down, mods);
    QCOMPARE(ed.multiCursorCount(), 1);
}

void TestCursorExtra::rebindable()
{
    QVERIFY(assignActionKey(Action::AddCursorDown,
                            QKeySequence(QStringLiteral("Ctrl+Shift+L"))));
    QVERIFY(assignActionKey(Action::MoveLineDown,
                            QKeySequence(QStringLiteral("Ctrl+Shift+J"))));
    EditorWidget ed;
    setup(ed, QStringLiteral("aa\nbb"));
    putCursor(ed, 0, 0);
    QTest::keyClick(&ed, Qt::Key_L,
                    Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(ed.multiCursorCount(), 2);
    QTest::keyClick(&ed, Qt::Key_Escape);
    putCursor(ed, 0, 0);
    QTest::keyClick(&ed, Qt::Key_J,
                    Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("bb\naa"));
    QTest::keyClick(&ed, Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), QStringLiteral("bb\naa"));
    QCOMPARE(ed.multiCursorCount(), 1);
}

QTEST_MAIN(TestCursorExtra)
#include "test_cursor_extra.moc"
