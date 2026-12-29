#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "core/QuickOpenIndex.h"

namespace {
bool writeFile(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(data) == data.size();
}

}  // namespace

class TestV12Quick : public QObject {
    Q_OBJECT
private slots:
    void quickOpenScanAndFilter();
    void quickOpenBinaryAndLimit();
};

void TestV12Quick::quickOpenScanAndFilter()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("sub/deep")));
    QVERIFY(root.mkpath(QStringLiteral("build")));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("top.v")), "module top;\n"));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("sub/top_v1.v")), "a"));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("sub/top_v2.v")), "b"));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("sub/deep/alpha.sv")), "c"));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("logo.png")), "x"));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("build/skip.v")), "d"));
    const QVector<QuickFile> files =
        scanQuickFiles(dir.path(), CancelFlag());
    QCOMPARE(files.size(), 5);
    bool sawPng = false;
    for (const QuickFile& f : files) {
        QVERIFY(!f.rel.contains(QStringLiteral("build/")));
        if (f.rel == QStringLiteral("logo.png")) {
            sawPng = f.binary;
        }
    }
    QVERIFY(sawPng);
    const QVector<QuickMatch> m2 =
        quickFilter(files, QStringLiteral("topv2"), 10);
    QVERIFY(!m2.isEmpty());
    QCOMPARE(files.at(m2.first().fileIndex).rel,
             QStringLiteral("sub/top_v2.v"));
    QVERIFY(!m2.first().positions.isEmpty());
    const QVector<QuickMatch> mAlpha =
        quickFilter(files, QStringLiteral("ALPHA"), 10);
    QCOMPARE(files.at(mAlpha.first().fileIndex).rel,
             QStringLiteral("sub/deep/alpha.sv"));
    const QVector<QuickMatch> none =
        quickFilter(files, QStringLiteral("zzzzzz"), 10);
    QVERIFY(none.isEmpty());
    QCOMPARE(quickBaseName(QStringLiteral("a/b/c.v")), QStringLiteral("c.v"));
}

void TestV12Quick::quickOpenBinaryAndLimit()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(writeFile(dir.filePath(QStringLiteral("z.png")), "x"));
    QVERIFY(writeFile(dir.filePath(QStringLiteral("a.v")), "x"));
    const QVector<QuickFile> files =
        scanQuickFiles(dir.path(), CancelFlag());
    const QVector<QuickMatch> empty = quickFilter(files, QString(), 10);
    QCOMPARE(empty.size(), 2);
    QCOMPARE(files.at(empty.at(0).fileIndex).rel, QStringLiteral("a.v"));
    QCOMPARE(files.at(empty.at(1).fileIndex).rel, QStringLiteral("z.png"));
    const QVector<QuickMatch> q = quickFilter(files, QStringLiteral("pn"), 1);
    QVERIFY(q.size() <= 1);
    CancelFlag cancel = makeCancelFlag();
    cancel->store(true);
    QVERIFY(scanQuickFiles(dir.path(), cancel).isEmpty());
    QVERIFY(quickFilter(files, QStringLiteral("a"), -1).isEmpty());
}

QTEST_MAIN(TestV12Quick)
#include "test_v12_quick.moc"
