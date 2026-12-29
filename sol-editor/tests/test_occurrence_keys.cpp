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
}  // namespace
class TestOccurrenceKeys : public QObject {
    Q_OBJECT
private slots:
    void init(); void cleanup();
    void selectNextOccurrence();
};

void TestOccurrenceKeys::init()
{
    resetActionKeys();
}

void TestOccurrenceKeys::cleanup()
{
    resetActionKeys();
}

void TestOccurrenceKeys::selectNextOccurrence()
{
    EditorWidget ed;
    setup(ed, QStringLiteral(
        "wire sig_a;\nassign sig_a = sig_a & other;\nwire signal_x;\n"));
    putCursor(ed, 0, 6);
    QTest::keyClick(&ed, Qt::Key_D, Qt::ControlModifier);
    QVERIFY(ed.textCursor().hasSelection());
    QCOMPARE(ed.textCursor().selectedText(), QStringLiteral("sig_a"));
    QCOMPARE(ed.multiCursorCount(), 1);
    QTest::keyClick(&ed, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(ed.multiCursorCount(), 2);
    QTest::keyClick(&ed, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(ed.multiCursorCount(), 3);
    QTest::keyClicks(&ed, QStringLiteral("sig_b"));
    QCOMPARE(ed.toPlainText(), QStringLiteral(
        "wire sig_b;\nassign sig_b = sig_b & other;\nwire signal_x;\n"));
    for (int i = 0; i < 5; ++i) {
        QTest::keyClick(&ed, Qt::Key_Z, Qt::ControlModifier);
    }
    QCOMPARE(ed.toPlainText(), QStringLiteral(
        "wire sig_a;\nassign sig_a = sig_a & other;\nwire signal_x;\n"));
    EditorWidget ed2;
    setup(ed2, QStringLiteral("a abc\nassign a = abc;\n"));
    putCursor(ed2, 0, 0);
    QTest::keyClick(&ed2, Qt::Key_D, Qt::ControlModifier);
    QTest::keyClick(&ed2, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(ed2.multiCursorCount(), 2);
    QTest::keyClicks(&ed2, QStringLiteral("Z"));
    QCOMPARE(ed2.toPlainText(), QStringLiteral("Z abc\nassign Z = abc;\n"));
}

QTEST_MAIN(TestOccurrenceKeys)
#include "test_occurrence_keys.moc"
