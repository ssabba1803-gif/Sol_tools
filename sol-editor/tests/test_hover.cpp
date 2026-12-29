#include <QTest>

#include "core/HoverInfo.h"
#include "core/ParamEval.h"

namespace {
HoverTip tipOnLine(const QString& line, const QString& needle, int offset = 0)
{
    const int pos = int(line.indexOf(needle)) + offset;
    return hoverAt(line, 0, pos, nullptr);
}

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

class TestHover : public QObject {
    Q_OBJECT
private slots:
    void evalArithmetic();
    void numberParsing();
    void rangeWidth();
    void literals();
};

void TestHover::evalArithmetic()
{
    QHash<QString, qint64> env;
    env.insert(QStringLiteral("A"), 8);
    QCOMPARE(ParamEval::eval(QStringLiteral("A * 4 + 1"), env).value, 33);
    QCOMPARE(ParamEval::eval(QStringLiteral("(A+2)*3"), env).value, 30);
    QCOMPARE(ParamEval::eval(QStringLiteral("A << 2"), env).value, 32);
    QCOMPARE(ParamEval::eval(QStringLiteral("A == 8 ? 5 : 9"), env).value, 5);
    QCOMPARE(ParamEval::eval(QStringLiteral("$clog2(A*8)"), env).value, 6);
    QCOMPARE(ParamEval::eval(QStringLiteral("~0 & 0xF"), env).value, 15);
    QVERIFY(!ParamEval::eval(QStringLiteral("1/0"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("B + 1"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("1 +"), env).ok);
    QCOMPARE(ParamEval::groupedBinary(0x1F40, 16),
             QStringLiteral("0001_1111_0100_0000"));
    QCOMPARE(ParamEval::groupedBinary(0x1F40, 0),
             QStringLiteral("0001_1111_0100_0000"));
    QCOMPARE(ParamEval::decHex(8000), QStringLiteral("8000 (0x1F40)"));
}

void TestHover::numberParsing()
{
    qint64 v = 0;
    int bits = 0;
    QVERIFY(ParamEval::parseNumber(QStringLiteral("16'h1F40"), &v, &bits));
    QCOMPARE(v, 8000);
    QCOMPARE(bits, 16);
    QVERIFY(ParamEval::parseNumber(QStringLiteral("8'b1010_0101"), &v,
                                   &bits));
    QCOMPARE(v, 165);
    QCOMPARE(bits, 8);
    QVERIFY(ParamEval::parseNumber(QStringLiteral("32'd8000"), &v, &bits));
    QCOMPARE(v, 8000);
    QCOMPARE(bits, 32);
    QVERIFY(ParamEval::parseNumber(QStringLiteral("0x1F40"), &v, &bits));
    QCOMPARE(v, 8000);
    QCOMPARE(bits, 16);
    QVERIFY(!ParamEval::parseNumber(QStringLiteral("8'hZZ"), &v, &bits));
    QVERIFY(!ParamEval::parseNumber(QStringLiteral("0x"), &v, &bits));
    QVERIFY(!ParamEval::parseNumber(QString(), &v, &bits));
}

void TestHover::rangeWidth()
{
    const HoverTip a = tipOnLine(
        QStringLiteral("input wire [31:12] addr;"),
        QStringLiteral("[31:12]"), 3);
    QVERIFY(a.valid);
    QCOMPARE(a.title, QStringLiteral("[31:12]"));
    QVERIFY(hasLine(a, QStringLiteral("20 bits")));
    const HoverTip b = tipOnLine(
        QStringLiteral("wire [0:7] bus;"), QStringLiteral("[0:7]"), 1);
    QVERIFY(b.valid);
    QVERIFY(b.plainText().contains(QStringLiteral("8 bits")));
    const HoverTip c = tipOnLine(QStringLiteral("x[999999:5] y;"),
                                 QStringLiteral("999999"), 0);
    QVERIFY(c.valid);
    QVERIFY(c.plainText().contains(QStringLiteral("999995 bits")));
}

void TestHover::literals()
{
    const HoverTip a = tipOnLine(
        QStringLiteral("assign x = 16'h1F40;"), QStringLiteral("16'h1F40"), 4);
    QVERIFY(a.valid);
    QVERIFY(hasLine(a, QStringLiteral("DEC  8000")));
    QVERIFY(hasLine(a, QStringLiteral("HEX  0x1F40")));
    QVERIFY(hasLine(a, QStringLiteral("BIN  0001_1111_0100_0000")));
    const HoverTip b = tipOnLine(
        QStringLiteral("reg [7:0] r = 8'b1010_0101;"),
        QStringLiteral("8'b1010_0101"), 2);
    QVERIFY(b.valid);
    QVERIFY(hasLine(b, QStringLiteral("DEC  165")));
    QVERIFY(hasLine(b, QStringLiteral("BIN  1010_0101")));
    const HoverTip c = tipOnLine(QStringLiteral("localparam X = 32'd8000;"),
                                 QStringLiteral("32'd8000"), 2);
    QVERIFY(c.valid);
    QVERIFY(hasLine(c, QStringLiteral("DEC  8000")));
    QVERIFY(c.plainText().contains(
        QStringLiteral("0000_0000_0000_0000_0001_1111_0100_0000")));
    const HoverTip d = tipOnLine(QStringLiteral("addr = 0x1F40;"),
                                 QStringLiteral("0x1F40"), 2);
    QVERIFY(d.valid);
    QVERIFY(hasLine(d, QStringLiteral("DEC  8000")));
    QVERIFY(hasLine(d, QStringLiteral("BIN  0001_1111_0100_0000")));
    const HoverTip bad = tipOnLine(QStringLiteral("x = 8'hZZ;"),
                                   QStringLiteral("hZZ"), 0);
    QVERIFY(!bad.valid);
}






QTEST_MAIN(TestHover)
#include "test_hover.moc"
