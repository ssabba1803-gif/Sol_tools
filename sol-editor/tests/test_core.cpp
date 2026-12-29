#include <QTest>
#include <QtTest/QTest>

#include "core/FileKinds.h"
#include "core/HighlightColors.h"
#include "core/SearchUtil.h"
#include "core/TextIo.h"
#include "core/TokenIndex.h"

class TestCore : public QObject {
    Q_OBJECT
private slots:
    void kinds();
    void tokenAt();
    void tokenIndex();
    void search();
};

void TestCore::kinds()
{
    QCOMPARE(detectKind("a.v"), DocKind::Verilog);
    QCOMPARE(detectKind("/x/y/cpu.SV"), DocKind::Verilog);
    QCOMPARE(detectKind("defs.vh"), DocKind::Verilog);
    QCOMPARE(detectKind("pkg.svh"), DocKind::Verilog);
    QCOMPARE(detectKind("Makefile"), DocKind::Makefile);
    QCOMPARE(detectKind("/src/makefile"), DocKind::Makefile);
    QCOMPARE(detectKind("GNUmakefile"), DocKind::Makefile);
    QCOMPARE(detectKind("rules.mk"), DocKind::Makefile);
    QCOMPARE(detectKind("README.md"), DocKind::Markdown);
    QCOMPARE(detectKind("notes.txt"), DocKind::Plain);
    QCOMPARE(detectKind("timing.sdc"), DocKind::Plain);
    QCOMPARE(detectKind("sim.log"), DocKind::Plain);
    QCOMPARE(detectKind("filelist.f"), DocKind::Plain);
    QCOMPARE(kindLabel(DocKind::Verilog), QStringLiteral("Verilog"));
    QVERIFY(fileDialogFilter().contains(QStringLiteral("*.sv")));
    QVERIFY(fileDialogFilter().contains(QStringLiteral("*.mk")));
}

void TestCore::tokenAt()
{
    QVERIFY(TokenIndex::isTokenChar(QLatin1Char('$')));
    QVERIFY(TokenIndex::isTokenChar(QLatin1Char('_')));
    QVERIFY(!TokenIndex::isTokenChar(QLatin1Char('.')));
    const QString line = QStringLiteral("assign data_q = data_q + 1;");
    int start = -1;
    int len = -1;
    QCOMPARE(TokenIndex::tokenAt(line, 9, &start, &len),
             QStringLiteral("data_q"));
    QCOMPARE(start, 7);
    QCOMPARE(len, 6);
    QCOMPARE(TokenIndex::tokenAt(line, line.size()),
             QStringLiteral("1"));
    QCOMPARE(TokenIndex::tokenAt(QStringLiteral("   "), 1), QString());
    QCOMPARE(TokenIndex::tokenAt(QStringLiteral("clk clk_div"), 1),
             QStringLiteral("clk"));
    QCOMPARE(TokenIndex::tokenAt(QStringLiteral("a $display(x);"), 5),
             QStringLiteral("$display"));
}

void TestCore::tokenIndex()
{
    const QString text = QStringLiteral(
        "wire clk;\n"
        "assign clk = clk_div; // clk\n"
        "endmodule\n");
    TokenIndex idx;
    idx.build(text);
    QVERIFY(idx.isValid());
    const QVector<TokenOccurrence> occ = idx.occurrences(QStringLiteral("clk"));
    QCOMPARE(occ.size(), 3);
    QCOMPARE(occ[0].line, 0);
    QCOMPARE(occ[0].col, 5);
    QCOMPARE(occ[0].len, 3);
    QCOMPARE(occ[1].line, 1);
    QCOMPARE(occ[1].col, 7);
    QCOMPARE(occ[2].line, 1);
    QCOMPARE(idx.occurrences(QStringLiteral("clk_div")).size(), 1);
    QCOMPARE(idx.occurrences(QStringLiteral("clk_div"))[0].line, 1);
    QVERIFY(idx.occurrences(QStringLiteral("missing")).isEmpty());
    QVERIFY(idx.totalTokens() >= 6);
    QVERIFY(idx.uniqueTokens() >= 4);
}

void TestCore::search()
{
    const QString text = QStringLiteral("Clk clk CLK clk_div clk");
    const QVector<MatchPos> sens =
        runSearch(text, QStringLiteral("clk"), true);
    QCOMPARE(sens.size(), 3);
    QCOMPARE(sens[0].pos, 4);
    const QVector<MatchPos> insens =
        runSearch(text, QStringLiteral("clk"), false);
    QCOMPARE(insens.size(), 5);
    bool truncated = true;
    QVERIFY(runSearch(text, QString(), false, nullptr, &truncated).isEmpty());
    QVERIFY(!truncated);
    QVERIFY(runSearch(text, QStringLiteral("zzz"), false).isEmpty());
    CancelFlag cancel = makeCancelFlag();
    cancel->store(true);
    const QVector<MatchPos> canceled =
        runSearch(text, QStringLiteral("clk"), false, cancel);
    QVERIFY(canceled.isEmpty());
}

QTEST_GUILESS_MAIN(TestCore)
#include "test_core.moc"
