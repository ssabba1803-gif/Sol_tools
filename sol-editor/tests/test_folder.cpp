#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "core/FolderScan.h"
#include "core/FolderSearch.h"

namespace {
void touchFile(const QString& path, const QByteArray& data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(data);
    }
    f.close();
}
}  // namespace

class TestFolder : public QObject {
    Q_OBJECT
private slots:
    void listingTruncation();
    void searchBasic();
    void searchLimits();
    void asyncService();
};

void TestFolder::listingTruncation()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QDir d(dir.path());
    QVERIFY(d.mkdir(QStringLiteral("sub")));
    for (int i = 0; i < 1505; ++i) {
        touchFile(dir.filePath(QStringLiteral("f%1.v").arg(i)),
                  QByteArray("x\n"));
    }
    const DirListing listing = scanDirSync(dir.path(), nullptr);
    QVERIFY(listing.ok);
    QVERIFY(listing.truncated);
    QCOMPARE(listing.entries.size(), 1500);
    QCOMPARE(listing.totalCount, 1506);
    const DirListing missing =
        scanDirSync(dir.filePath(QStringLiteral("nope")), nullptr);
    QVERIFY(!missing.ok);
    QVERIFY(!missing.error.isEmpty());
}

void TestFolder::searchBasic()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    touchFile(dir.filePath(QStringLiteral("a.v")),
              QByteArray("module top;\nwire clk; // CLK\nendmodule\n"));
    touchFile(dir.filePath(QStringLiteral("sub/b.v")),
              QByteArray("assign clk = 1;\n"));
    touchFile(dir.filePath(QStringLiteral("sub/.hidden.v")),
              QByteArray("clk\n"));
    touchFile(dir.filePath(QStringLiteral("node_modules/x.v")),
              QByteArray("clk\n"));
    touchFile(dir.filePath(QStringLiteral("deck.pptx")),
              QByteArray("PK\x03\x04clk", 7));
    touchFile(dir.filePath(QStringLiteral("raw.dat")),
              QByteArray("ab\0clk", 6));
    const FolderSearchOutcome out =
        searchFolderSync(dir.path(), QStringLiteral("clk"), false, nullptr);
    QVERIFY(out.error.isEmpty());
    QCOMPARE(out.files.size(), 2);
    QCOMPARE(out.totalMatches, 3);
    QCOMPARE(out.scannedFiles, 2);
    QVERIFY(out.skippedFiles >= 2);
    QCOMPARE(out.files.at(0).lines.at(0), 2);
    QCOMPARE(out.files.at(0).cols.at(0), 5);
    QVERIFY(out.files.at(0).previews.at(0).contains(
        QStringLiteral("wire clk")));
    const FolderSearchOutcome cs =
        searchFolderSync(dir.path(), QStringLiteral("CLK"), true, nullptr);
    QCOMPARE(cs.totalMatches, 1);
    const FolderSearchOutcome empty =
        searchFolderSync(dir.path(), QString(), false, nullptr);
    QVERIFY(empty.files.isEmpty());
    const FolderSearchOutcome bad =
        searchFolderSync(dir.filePath(QStringLiteral("nope")),
                         QStringLiteral("clk"), false, nullptr);
    QVERIFY(!bad.error.isEmpty());
    CancelFlag cancel = makeCancelFlag();
    cancel->store(true);
    const FolderSearchOutcome canceled =
        searchFolderSync(dir.path(), QStringLiteral("clk"), false, cancel);
    QVERIFY(canceled.canceled);
}

void TestFolder::searchLimits()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QString big;
    big.reserve(20005 * 3);
    for (int i = 0; i < 20005; ++i) {
        big += QStringLiteral("aa\n");
    }
    touchFile(dir.filePath(QStringLiteral("big.txt")), big.toUtf8());
    const FolderSearchOutcome m = searchFolderSync(
        dir.path(), QStringLiteral("aa"), false, nullptr);
    QVERIFY(m.matchLimitHit);
    QCOMPARE(m.totalMatches, kMaxFolderMatches);
    QTemporaryDir many;
    QVERIFY(many.isValid());
    for (int i = 0; i < 1503; ++i) {
        touchFile(many.filePath(QStringLiteral("m%1.v").arg(i)),
                  QByteArray("hit\n"));
    }
    const FolderSearchOutcome f = searchFolderSync(
        many.path(), QStringLiteral("hit"), false, nullptr);
    QVERIFY(f.fileLimitHit);
    QCOMPARE(f.files.size(), 1500);
}

void TestFolder::asyncService()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    touchFile(dir.filePath(QStringLiteral("a.v")), QByteArray("clk\n"));
    FolderSearchService service;
    QSignalSpy spy(&service, &FolderSearchService::found);
    service.search(dir.path(), QStringLiteral("clk"), false, 42);
    QVERIFY(spy.wait(3000));
    const auto out =
        spy.takeFirst().at(0).value<FolderSearchOutcome>();
    QCOMPARE(out.requestId, quint64(42));
    QCOMPARE(out.totalMatches, 1);
    QVERIFY(!out.canceled);
}

QTEST_GUILESS_MAIN(TestFolder)
#include "test_folder.moc"
