#include <QTemporaryDir>
#include <QTest>
#include "core/ProjectIndex.h"
#include "core/VerilogDecl.h"
namespace {
}  // namespace
class TestV12Index : public QObject {
    Q_OBJECT
private slots:
    void definitions();
    void moduleAndDefine();
    void paramsCollect();
    void portsCollect();
};
void TestV12Index::definitions()
{
    const QString text = QStringLiteral(
        "module top (\n"
        "  input wire clk,\n"
        "  input [7:0] data,\n"
        "  output reg ready\n"
        ");\n"
        "  wire flag;\n"
        "  reg [3:0] chained_a, chained_b;\n"
        "  logic auto_sig;\n"
        "  assign ready = flag;\n"
        "  // wire commented_out;\n"
        "  sub u0 (.clk(clk));\n"
        "endmodule\n");
    const DeclPos clk = VerilogDecl::findDefinition(text,
                                                    QStringLiteral("clk"));
    QVERIFY(clk.ok());
    QCOMPARE(clk.line, 1);
    QCOMPARE(clk.col, 13);
    const DeclPos ready = VerilogDecl::findDefinition(
        text, QStringLiteral("ready"));
    QCOMPARE(ready.line, 3);
    const DeclPos flag = VerilogDecl::findDefinition(
        text, QStringLiteral("flag"));
    QCOMPARE(flag.line, 5);
    QCOMPARE(VerilogDecl::findDefinition(text,
                 QStringLiteral("chained_b")).line, 6);
    QCOMPARE(VerilogDecl::findDefinition(text,
                 QStringLiteral("auto_sig")).line, 7);
    QVERIFY(!VerilogDecl::findDefinition(text,
              QStringLiteral("commented_out")).ok());
    QVERIFY(!VerilogDecl::findDefinition(text, QStringLiteral("assign")).ok());
    QVERIFY(!VerilogDecl::findDefinition(text, QString()).ok());
}
void TestV12Index::moduleAndDefine()
{
    const QString text = QStringLiteral(
        "`define USE_FPGA 1\n"
        "`define ADD(a, b) ((a)+(b))\n"
        "module automatic sub_ala #(parameter W = 8) (\n"
        "  input clk\n"
        ");\n"
        "`ifdef USE_FPGA\n"
        "  wire inside;\n"
        "`endif\n"
        "endmodule\n");
    const DeclPos d = VerilogDecl::findDefinition(
        text, QStringLiteral("USE_FPGA"));
    QVERIFY(d.ok());
    QCOMPARE(d.line, 0);
    const DeclPos add = VerilogDecl::findDefinition(
        text, QStringLiteral("ADD"));
    QCOMPARE(add.line, 1);
    const DeclPos m = VerilogDecl::findDefinition(
        text, QStringLiteral("sub_ala"));
    QVERIFY(m.ok());
    QCOMPARE(m.line, 2);
    const DeclPos mod = VerilogDecl::findModuleDefinition(
        text, QStringLiteral("sub_ala"));
    QVERIFY(mod.ok());
    QCOMPARE(mod.line, 2);
    QVERIFY(!VerilogDecl::findModuleDefinition(
        text, QStringLiteral("USE_FPGA")).ok());
    QCOMPARE(VerilogDecl::findDefinition(text,
             QStringLiteral("inside")).line, 6);
}
void TestV12Index::paramsCollect()
{
    const QString text = QStringLiteral(
        "`define BASE 4\n"
        "module m #(\n"
        "  parameter int W = 8,\n"
        "  parameter DEPTH = BASE * 2,\n"
        "  localparam AW = $clog2(DEPTH)\n"
        ") (\n"
        "  input clk\n"
        ");\n"
        "  parameter [3:0] MODE = 4'hA;\n"
        "  // localparam HIDDEN = 1;\n"
        "endmodule\n");
    const QHash<QString, ParamDef> p = VerilogDecl::collectParams(text);
    QCOMPARE(p.value(QStringLiteral("BASE")).expr, QStringLiteral("4"));
    QCOMPARE(p.value(QStringLiteral("W")).expr, QStringLiteral("8"));
    QCOMPARE(p.value(QStringLiteral("DEPTH")).expr,
             QStringLiteral("BASE * 2"));
    QCOMPARE(p.value(QStringLiteral("AW")).expr,
             QStringLiteral("$clog2(DEPTH)"));
    QCOMPARE(p.value(QStringLiteral("MODE")).expr,
             QStringLiteral("4'hA"));
    QCOMPARE(p.value(QStringLiteral("MODE")).kind,
             QStringLiteral("parameter"));
    QVERIFY(!p.contains(QStringLiteral("HIDDEN")));
    QVERIFY(!p.contains(QStringLiteral("clk")));
}
void TestV12Index::portsCollect()
{
    const QString text = QStringLiteral(
        "module other (input z);\nendmodule\n"
        "module sub_ala (\n"
        "  input clk,\n"
        "  input wire [7:0] dbg_bus,\n"
        "  output reg signed [1:0] st\n"
        ");\n"
        "endmodule\n"
        "module top (input a);\nendmodule\n");
    const QVector<PortDecl> ports =
        VerilogDecl::collectPorts(text, QStringLiteral("sub_ala"));
    QCOMPARE(ports.size(), 3);
    QCOMPARE(ports.at(0).name, QStringLiteral("clk"));
    QCOMPARE(ports.at(0).direction, QStringLiteral("input"));
    QCOMPARE(ports.at(0).net, QString());
    QCOMPARE(ports.at(1).name, QStringLiteral("dbg_bus"));
    QCOMPARE(ports.at(1).net, QStringLiteral("wire"));
    QCOMPARE(ports.at(1).range, QStringLiteral("[7:0]"));
    QCOMPARE(ports.at(2).name, QStringLiteral("st"));
    QCOMPARE(ports.at(2).direction, QStringLiteral("output"));
    QCOMPARE(ports.at(2).net, QStringLiteral("reg"));
    QCOMPARE(ports.at(2).range, QStringLiteral("[1:0]"));
    const QVector<PortDecl> other =
        VerilogDecl::collectPorts(text, QStringLiteral("missing"));
    QVERIFY(other.isEmpty());
}
QTEST_MAIN(TestV12Index)
#include "test_v12_index.moc"
