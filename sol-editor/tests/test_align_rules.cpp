#include <QTest>
#include "core/RtlAlign.h"
#include "editor/EditorWidget.h"
class TestAlignRules : public QObject {
    Q_OBJECT
private slots:
    void fixedIndentAndTabs();
    void instances();
};
void TestAlignRules::fixedIndentAndTabs()
{
    const QString src = QStringLiteral(
        "module m (\n"
        "\tinput logic clk,\n"
        "\toutput logic [3:0] q\n"
        ");\n"
        "\twire a;\n"
        "\tassign a = clk; // \\tkeep\n");
    const QString out = alignRtlText(src);
    QVERIFY(!out.contains(QLatin1Char('\t')));
    QVERIFY(out.contains(QStringLiteral("     input  logic       clk,\n")));
    QVERIFY(out.contains(QStringLiteral("     output logic [3:0] q\n")));
    QVERIFY(out.contains(QStringLiteral("    wire a;\n")));
    QVERIFY(out.contains(QStringLiteral("    assign a = clk; //")));
    QCOMPARE(alignRtlText(out), out);
    const QString strTab = QStringLiteral("assign msg = \"a\\tb\";\n");
    QCOMPARE(expandRtlTabs(strTab), strTab);
    QCOMPARE(expandRtlTabs(QStringLiteral("\ta\tb\n")),
             QStringLiteral("    a    b\n"));
}
void TestAlignRules::instances()
{
    const QString src = QStringLiteral(
        "\tsub u_sub (\n"
        "\t\t.clk (clk),\n"
        "\t\t.rst_n(rst_n)\n"
        "\t);\n"
        "\tsub #(.W(8)) u_two (\n"
        "\t);\n"
        "\tmodule not_inst (\n");
    const QString out = alignRtlText(src);
    QVERIFY(out.contains(QStringLiteral("     sub u_sub (\n")));
    QVERIFY(out.contains(QStringLiteral("     sub #(.W(8)) u_two (\n")));
    QVERIFY(out.contains(QStringLiteral("        .clk   (clk),\n")));
    QVERIFY(out.contains(QStringLiteral("        .rst_n (rst_n)\n")));
    QVERIFY(out.contains(QStringLiteral("    module not_inst (\n")));
    QCOMPARE(alignRtlText(out), out);
}
QTEST_MAIN(TestAlignRules)
#include "test_align_rules.moc"
