#include <QTest>

#include "core/HoverInfo.h"
#include "core/ParamEval.h"

namespace {
bool hasLine(const HoverTip& tip, const QString& part)
{
    for (const QString& l : tip.lines) {
        if (l.contains(part)) {
            return true;
        }
    }
    return false;
}
}  // namespace

class TestHoverVar : public QObject {
    Q_OBJECT
private slots:
    void parameters();
    void parameterCycleAndDivideZero();
    void instancePort();
    void instancePortFromModules();
    void redteamEdges();
};

void TestHoverVar::parameters()
{
    const QString text = QStringLiteral(
        "`define USE_FPGA 1\n"
        "localparam DATA_W = 8 * 4;\n"
        "parameter DEPTH = DATA_W * 2;\n"
        "localparam AW = $clog2(DEPTH);\n"
        "wire [DATA_W-1:0] data;\n");
    const QString line4 = QStringLiteral("wire [DATA_W-1:0] data;");
    const HoverTip a = hoverAt(text, 4,
                               line4.indexOf(QStringLiteral("DATA_W")) + 2,
                               nullptr);
    QVERIFY(a.valid);
    QCOMPARE(a.title, QStringLiteral("DATA_W"));
    QVERIFY(a.plainText().contains(QStringLiteral("8 * 4 = 32 (0x20)")));
    QVERIFY(hasLine(a, QStringLiteral("localparam")));
    const HoverTip b = hoverAt(text, 2, 11, nullptr);
    QVERIFY(b.valid);
    QVERIFY(b.plainText().contains(QStringLiteral("DATA_W * 2 = 64 (0x40)")));
    const HoverTip c = hoverAt(text, 0, 8, nullptr);
    QVERIFY(c.valid);
    QCOMPARE(c.title, QStringLiteral("USE_FPGA"));
    QVERIFY(c.plainText().contains(QStringLiteral("1 (0x1)")));
    const HoverTip d = hoverAt(text, 3, 11, nullptr);
    QVERIFY(d.valid);
    QVERIFY(d.plainText().contains(QStringLiteral("6 (0x6)")));
}

void TestHoverVar::parameterCycleAndDivideZero()
{
    const QString text = QStringLiteral(
        "parameter A = B;\n"
        "parameter B = A;\n"
        "localparam X = 1 / 0;\n");
    const HoverTip a = hoverAt(text, 0, 11, nullptr);
    QVERIFY(a.valid);
    QVERIFY(a.plainText().contains(QStringLiteral("B")));
    QVERIFY(!a.plainText().contains(QStringLiteral("0x")));
    const HoverTip x = hoverAt(text, 2, 11, nullptr);
    QVERIFY(x.valid);
    QVERIFY(x.plainText().contains(QStringLiteral("1 / 0")));
}

void TestHoverVar::instancePort()
{
    const QString text = QStringLiteral(
        "module sub_ala (\n"
        "    input clk,\n"
        "    input rstn,\n"
        "    input wire [7:0] dbg_bus,\n"
        "    output reg [1:0] st\n"
        ");\n"
        "endmodule\n"
        "module top (input clk, input rstn1);\n"
        "  sub_ala u_ala (\n"
        "    .clk (clk),\n"
        "    .rstn (rstn1),\n"
        "    .dbg_bus (8'h0),\n"
        "    .st ()\n"
        "  );\n"
        "endmodule\n");
    const int lineRstn = 10;
    const HoverTip a = hoverAt(text, lineRstn, 6, nullptr);
    QVERIFY(a.valid);
    QVERIFY(a.title.contains(QStringLiteral(".rstn")));
    QVERIFY(a.plainText().contains(QStringLiteral("input [0:0] rstn")));
    const HoverTip b = hoverAt(text, 9, 6, nullptr);
    QVERIFY(b.valid);
    QVERIFY(b.plainText().contains(QStringLiteral("input [0:0] clk")));
    const HoverTip c = hoverAt(text, 11, 8, nullptr);
    QVERIFY(c.valid);
    QVERIFY(c.plainText().contains(
        QStringLiteral("input wire [7:0] dbg_bus")));
    const HoverTip d = hoverAt(text, 12, 5, nullptr);
    QVERIFY(d.valid);
    QVERIFY(d.plainText().contains(
        QStringLiteral("output reg [1:0] st")));
    const HoverTip miss = hoverAt(text, 10, 15, nullptr);
    QVERIFY(!miss.valid || !miss.title.contains(QStringLiteral("rstn")));
}

void TestHoverVar::instancePortFromModules()
{
    const QString sub = QStringLiteral(
        "module sub_ala (input clk, input rstn);\nendmodule\n");
    const QString top = QStringLiteral(
        "module top (input clk, input rstn1);\n"
        "  sub_ala u_ala (\n"
        "    .rstn (rstn1)\n"
        "  );\n"
        "endmodule\n");
    HoverContext ctx;
    ctx.modules.insert(QStringLiteral("sub_ala"), sub);
    const HoverTip t = hoverAt(top, 2, 5, &ctx);
    QVERIFY(t.valid);
    QVERIFY(t.plainText().contains(QStringLiteral("input [0:0] rstn")));
    QVERIFY(t.plainText().contains(QStringLiteral("sub_ala")));
}

void TestHoverVar::redteamEdges()
{
    QVERIFY(!hoverAt(QString(), 0, 0, nullptr).valid);
    QVERIFY(!hoverAt(QStringLiteral("a"), 5, 0, nullptr).valid);
    QVERIFY(!hoverAt(QStringLiteral("wire a;"), 0, 999, nullptr).valid);
    QVERIFY(!hoverAt(QStringLiteral("x = 0x1F40;"), 0, -4, nullptr).valid);
    QVERIFY(!hoverAt(QStringLiteral("[31: x = 1;"), 0, 6, nullptr).valid);
    QVERIFY(!hoverAt(QStringLiteral("unknown_name;"), 0, 2, nullptr).valid);
    QVERIFY(!hoverAt(QStringLiteral("sub u ( .p (x),"), 0, 9,
                     nullptr).valid);
}

QTEST_MAIN(TestHoverVar)
#include "test_hover_var.moc"
