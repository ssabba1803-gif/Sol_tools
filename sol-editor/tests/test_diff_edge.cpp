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

int rowOfRight(const DiffResult& r, int right)
{
    for (int i = 0; i < r.rows.size(); ++i) {
        if (r.rows.at(i).right == right) {
            return i;
        }
    }
    return -1;
}
}  // namespace

class TestDiffEdge : public QObject {
    Q_OBJECT
private slots:
    void smartSimilarityOrder();
    void smartEnterBlank();
    void crlfAndTrailing();
    void emptyAndOneSide();
    void hugeAndRedteam();
};

void TestDiffEdge::smartSimilarityOrder()
{
    const QString l = QStringLiteral("wire alpha_signal = 1;\n");
    const QString rr = QStringLiteral(
        "wire beta_signal = 2;\nwire alpha_signal = 3;\n");
    const DiffResult r = computeDiff(l, rr, DiffMode::Smart, false);
    QCOMPARE(r.rows.size(), 2);
    QCOMPARE(r.rows.at(0).kind, DiffKind::Added);
    QCOMPARE(r.rows.at(1).kind, DiffKind::Modified);
    QCOMPARE(r.rows.at(1).left, 0);
    QCOMPARE(r.rows.at(1).right, 1);
    QCOMPARE(rowOfRight(r, 1), 1);
    QVERIFY(!r.rows.at(1).leftSpans.isEmpty());
    QCOMPARE(r.changedCount(), 1);
}

void TestDiffEdge::smartEnterBlank()
{
    const QString l = QStringLiteral("a\n\nb\n");
    const QString rr = QStringLiteral("a\nb\n");
    const DiffResult r = computeDiff(l, rr, DiffMode::Smart, false);
    QCOMPARE(countKind(r, DiffKind::Removed), 1);
    QCOMPARE(countKind(r, DiffKind::Equal), 2);
    QCOMPARE(r.changedCount(), 1);
}

void TestDiffEdge::crlfAndTrailing()
{
    const DiffResult r = computeDiff(
        QStringLiteral("a\r\nb\r\n"), QStringLiteral("a\nb\n"),
        DiffMode::Smart, false);
    QCOMPARE(r.changedCount(), 0);
    QCOMPARE(diffSplitLines(QStringLiteral("a\nb")).size(), 2);
    QCOMPARE(diffSplitLines(QStringLiteral("")).size(), 0);
    QCOMPARE(diffSplitLines(QStringLiteral("\n\n")).size(), 2);
}

void TestDiffEdge::emptyAndOneSide()
{
    const DiffResult both = computeDiff(QString(), QString(),
                                        DiffMode::Smart, false);
    QCOMPARE(both.rows.size(), 0);
    QCOMPARE(both.changedCount(), 0);
    const DiffResult added = computeDiff(QString(), QStringLiteral("x\ny\n"),
                                         DiffMode::LineFixed, false);
    QCOMPARE(countKind(added, DiffKind::Added), 2);
    const DiffResult removed = computeDiff(QStringLiteral("x\n"), QString(),
                                           DiffMode::Smart, false);
    QCOMPARE(countKind(removed, DiffKind::Removed), 1);
}

void TestDiffEdge::hugeAndRedteam()
{
    const QString longA = QString(40000, QLatin1Char('a'));
    const QString longB =
        QString(40000, QLatin1Char('a')) + QStringLiteral("b");
    const DiffResult r = computeDiff(longA + QStringLiteral("\n"),
                                     longB + QStringLiteral("\n"),
                                     DiffMode::Smart, false);
    QCOMPARE(r.rows.size(), 1);
    QCOMPARE(r.rows.at(0).kind, DiffKind::Modified);
    QStringList a;
    QStringList b;
    for (int i = 0; i < 300; ++i) {
        a << QStringLiteral("left line %1").arg(i);
        b << QStringLiteral("right line %1").arg(i * 3);
    }
    const DiffResult big = computeDiff(a.join(QLatin1Char('\n')),
                                       b.join(QLatin1Char('\n')),
                                       DiffMode::Smart, false);
    QVERIFY(big.rows.size() >= 300);
    QVERIFY(big.changedCount() >= 1);
    const DiffResult blanks = computeDiff(
        QStringLiteral("\n\n\n"), QStringLiteral(" \n \n \n"),
        DiffMode::Smart, false);
    QCOMPARE(blanks.changedCount(), 0);
}

QTEST_MAIN(TestDiffEdge)
#include "test_diff_edge.moc"
