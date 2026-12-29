#include <QTest>

#include "core/DiffEngine.h"

namespace {
int countKind(const DiffResult& r, DiffKind kind)
{
    int n = 0;
    for (const DiffRow& row : r.rows) {
        if (row.kind == kind) {
            ++n;
        }
    }
    return n;
}

QString spanText(const QString& line, const QVector<DiffSpan>& spans)
{
    QString out;
    for (const DiffSpan& s : spans) {
        out += line.mid(s.start, s.len) + QLatin1Char('|');
    }
    return out;
}

}  // namespace

class TestDiff : public QObject {
    Q_OBJECT
private slots:
    void lineFixedBasic();
    void lineFixedIgnoreWs();
    void smartBlankCorrection();
    void smartPairingAndInline();
};

void TestDiff::lineFixedBasic()
{
    const DiffResult r = computeDiff(
        QStringLiteral("a\nb\nc\n"), QStringLiteral("a\nB\nc\nd\n"),
        DiffMode::LineFixed, false);
    QCOMPARE(r.rows.size(), 4);
    QCOMPARE(r.rows.at(0).kind, DiffKind::Equal);
    QCOMPARE(r.rows.at(1).kind, DiffKind::Modified);
    QCOMPARE(r.rows.at(2).kind, DiffKind::Equal);
    QCOMPARE(r.rows.at(3).kind, DiffKind::Added);
    QCOMPARE(r.rows.at(3).left, -1);
    QCOMPARE(r.rows.at(3).right, 3);
    QCOMPARE(r.changedCount(), 2);
    QCOMPARE(r.blocks.at(0), 1);
    QCOMPARE(r.blocks.at(1), 3);
    const DiffResult shortRight = computeDiff(
        QStringLiteral("a\nb\nc\n"), QStringLiteral("a\n"),
        DiffMode::LineFixed, false);
    QCOMPARE(countKind(shortRight, DiffKind::Removed), 2);
}

void TestDiff::lineFixedIgnoreWs()
{
    const DiffResult noWs = computeDiff(
        QStringLiteral("wire  a = b;\n"), QStringLiteral("wire a = b;\n"),
        DiffMode::LineFixed, true);
    QCOMPARE(noWs.changedCount(), 0);
    const DiffResult withWs = computeDiff(
        QStringLiteral("wire  a = b;\n"), QStringLiteral("wire a = b;\n"),
        DiffMode::LineFixed, false);
    QCOMPARE(withWs.changedCount(), 1);
    QCOMPARE(withWs.rows.at(0).kind, DiffKind::Modified);
}

void TestDiff::smartBlankCorrection()
{
    const DiffResult r = computeDiff(
        QStringLiteral("line1\nline2\nline3\n"),
        QStringLiteral("line1\n\nline2\nline3\n"),
        DiffMode::Smart, false);
    QCOMPARE(r.rows.size(), 4);
    QCOMPARE(r.rows.at(1).kind, DiffKind::Added);
    QCOMPARE(r.changedCount(), 1);
    QCOMPARE(countKind(r, DiffKind::Equal), 3);
}

void TestDiff::smartPairingAndInline()
{
    const QString l = QStringLiteral(
        "input wire rstn, // TOP -> u_a\n"
        "input wire [7:0] MS_ctrl, // ASIC only\n");
    const QString rr = QStringLiteral(
        "input wire rstn, // TOP -> u_a, u_a1b\n"
        "`ifndef USE_FPGA\n"
        "input wire [7:0] MS_ctrl, // ASIC only\n"
        "`endif\n");
    const DiffResult r = computeDiff(l, rr, DiffMode::Smart, false);
    QCOMPARE(r.rows.at(0).kind, DiffKind::Modified);
    QCOMPARE(r.rows.at(0).left, 0);
    QCOMPARE(r.rows.at(0).right, 0);
    QVERIFY(!r.rows.at(0).rightSpans.isEmpty());
    QCOMPARE(r.rows.at(1).kind, DiffKind::Added);
    QCOMPARE(r.rows.at(2).kind, DiffKind::Equal);
    QCOMPARE(r.changedCount(), 2);
    const DiffResult span = computeDiff(
        QStringLiteral("assign out = a & b;\n"),
        QStringLiteral("assign out = a & c;\n"), DiffMode::Smart, false);
    QCOMPARE(span.rows.at(0).kind, DiffKind::Modified);
    QCOMPARE(spanText(QStringLiteral("assign out = a & b;"),
                      span.rows.at(0).leftSpans),
             QStringLiteral("b|"));
    QCOMPARE(spanText(QStringLiteral("assign out = a & c;"),
                      span.rows.at(0).rightSpans),
             QStringLiteral("c|"));
}






QTEST_MAIN(TestDiff)
#include "test_diff.moc"
