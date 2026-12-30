#include <QElapsedTimer>
#include <QTest>
#include "core/RtlAlign.h"
#include "editor/EditorWidget.h"
class TestAlign : public QObject {
    Q_OBJECT
private slots:
    void ports();
    void decls();
    void connects();
    void assigns();
    void comments();
    void safety();
    void editorUndoAndSelection();
    void perf();
};
void TestAlign::ports()
{
    const QString src = QStringLiteral(
        "    input logic clk, // clock\n"
        "    input [7:0] data,\n"
        "    output wire [15:0] result, // out\n"
        "    inout b;\n");
    const QString exp = QStringLiteral(
        "     input  logic        clk, // clock\n"
        "     input        [7:0]  data,\n"
        "     output wire  [15:0] result, // out\n"
        "     inout               b;\n");
    QCOMPARE(alignRtlText(src), exp);
    QCOMPARE(alignRtlText(exp), exp);
}
void TestAlign::decls()
{
    const QString src = QStringLiteral(
        "wire clk;\n"
        "wire [7:0] data;\n"
        "reg signed [15:0] counter; // c\n");
    const QString exp = QStringLiteral(
        "wire              clk;\n"
        "wire       [7:0]  data;\n"
        "reg signed [15:0] counter; // c\n");
    QCOMPARE(alignRtlText(src), exp);
}
void TestAlign::connects()
{
    const QString src = QStringLiteral(
        "    .clk (clk),\n"
        "    .rst_n(rst_n),\n"
        "    .data_in (data_in) // in\n");
    const QString exp = QStringLiteral(
        "    .clk     (clk),\n"
        "    .rst_n   (rst_n),\n"
        "    .data_in (data_in) // in\n");
    QCOMPARE(alignRtlText(src), exp);
}
void TestAlign::assigns()
{
    const QString src = QStringLiteral(
        "    assign a = b;\n"
        "    assign long_name = c + d; // sum\n");
    const QString exp = QStringLiteral(
        "    assign a         = b;\n"
        "    assign long_name = c + d; // sum\n");
    QCOMPARE(alignRtlText(src), exp);
}
void TestAlign::comments()
{
    const QString src = QStringLiteral(
        "foo bar; // one\n"
        "longer_name = 1; // two\n"
        "    x(); // three\n"
        "\n"
        "solo(); // alone\n");
    const QString exp = QStringLiteral(
        "foo bar;          // one\n"
        "longer_name = 1;  // two\n"
        "    x();          // three\n"
        "\n"
        "solo(); // alone\n");
    QCOMPARE(alignRtlText(src), exp);
}
void TestAlign::safety()
{
    const QString src = QStringLiteral(
        "assign msg = \"a // b = c\";\n"
        "/* input logic a;\n"
        "   output logic bb; */\n"
        "assign x = 1; /* block */\n"
        "`define WIDTH 8\n"
        "    input logic a; // keep\n"
        "    input logic bb; // keep\n");
    const QString out = alignRtlText(src);
    QVERIFY(out.contains(QStringLiteral("\"a // b = c\"")));
    QVERIFY(out.contains(QStringLiteral("/* input logic a;")));
    QVERIFY(out.contains(QStringLiteral("   output logic bb; */")));
    QVERIFY(out.contains(QStringLiteral("assign x = 1; /* block */")));
    QVERIFY(out.contains(QStringLiteral("`define WIDTH 8")));
    QVERIFY(out.contains(QStringLiteral("input logic a;   // keep")));
    QVERIFY(out.contains(QStringLiteral("input logic bb;  // keep")));
}
void TestAlign::editorUndoAndSelection()
{
    EditorWidget ed;
    ed.resize(720, 480);
    ed.show();
    ed.setLoadedText(QStringLiteral(
        "assign a = b;\n"
        "assign longer = c;\n"
        "assign x = y;\n"
        "assign zz = w;\n"), false, TextEncoding::Utf8);
    ed.selectRange(2, 0, 0);
    QTest::keyClick(&ed, Qt::Key_A, Qt::AltModifier);
    QStringList lines = ed.toPlainText().split(QLatin1Char('\n'));
    QCOMPARE(lines[1], QStringLiteral("assign longer = c;"));
    QCOMPARE(lines[2], QStringLiteral("assign x      = y;"));
    QCOMPARE(lines[3], QStringLiteral("assign zz     = w;"));
    ed.undo();
    QCOMPARE(ed.toPlainText(), QStringLiteral(
        "assign a = b;\n"
        "assign longer = c;\n"
        "assign x = y;\n"
        "assign zz = w;\n"));
    ed.setTextCursor(QTextCursor(ed.document()));
    QTest::keyClick(&ed, Qt::Key_A, Qt::AltModifier);
    QVERIFY(ed.toPlainText().startsWith(
        QStringLiteral("assign a      = b;\n")));
    ed.undo();
    QCOMPARE(ed.toPlainText().split(QLatin1Char('\n'))[0],
             QStringLiteral("assign a = b;"));
}
void TestAlign::perf()
{
    QString text;
    text.reserve(10000 * 40);
    for (int i = 0; i < 2500; ++i) {
        text += QStringLiteral("    input logic [7:0] sig%1, // c\n"
                               "    input [15:0] data%1,\n"
                               "    .p%1 (n%1),\n"
                               "    assign out%1 = in%1 + 1; // a\n")
                    .arg(i % 10);
    }
    QElapsedTimer t;
    t.start();
    const QString out = alignRtlText(text);
    const qint64 ms = t.elapsed();
    QCOMPARE(out.count(QLatin1Char('\n')), text.count(QLatin1Char('\n')));
    QVERIFY(ms < 600);
}
QTEST_MAIN(TestAlign)
#include "test_align.moc"
