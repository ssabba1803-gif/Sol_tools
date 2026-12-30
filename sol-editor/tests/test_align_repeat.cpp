#include <QTest>
#include "core/RtlAlign.h"
#include "editor/EditorWidget.h"
class TestAlignRepeat : public QObject {
    Q_OBJECT
private slots:
    void repeatedRuns();
};
void TestAlignRepeat::repeatedRuns()
{
    EditorWidget ed;
    ed.resize(720, 480);
    ed.show();
    ed.setLoadedText(QStringLiteral(
        "module m (\n"
        "  input logic clk,\n"
        "  output logic q\n"
        ");\n"), false, TextEncoding::Utf8);
    QTest::keyClick(&ed, Qt::Key_A, Qt::AltModifier);
    const QString once = ed.toPlainText();
    QVERIFY(once.contains(QStringLiteral("     input  logic clk,\n")));
    QTest::keyClick(&ed, Qt::Key_A, Qt::AltModifier);
    QTest::keyClick(&ed, Qt::Key_A, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), once);
    QTextCursor c = ed.textCursor();
    c.setPosition(ed.toPlainText().indexOf(QStringLiteral(");")));
    ed.setTextCursor(c);
    QTest::keyClicks(&ed, QStringLiteral("  input [7:0] d,"));
    QTest::keyClick(&ed, Qt::Key_Return);
    QTest::keyClick(&ed, Qt::Key_A, Qt::AltModifier);
    const QString second = ed.toPlainText();
    QVERIFY(second.contains(QStringLiteral("     input        [7:0] d,\n")));
    QVERIFY(second.contains(QStringLiteral("     output logic       q\n")));
    QTest::keyClick(&ed, Qt::Key_A, Qt::AltModifier);
    QCOMPARE(ed.toPlainText(), second);
    QVERIFY(ed.textCursor().blockNumber() >= 0);
}
QTEST_MAIN(TestAlignRepeat)
#include "test_align_repeat.moc"
