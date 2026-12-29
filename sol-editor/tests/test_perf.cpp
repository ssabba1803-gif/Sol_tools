#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <cstdio>

#include "PerfData.h"
#include "core/FileLoadService.h"
#include "core/SearchService.h"
#include "core/SearchUtil.h"
#include "core/TextIo.h"
#include "core/TokenIndex.h"
#include "editor/EditorWidget.h"
using namespace perf;
class TestPerf : public QObject {
    Q_OBJECT
private slots:
    void loadAndHighlight();
    void largeFileSkipsHighlighter();
    void longSingleLine();
    void tokenIndexBuild();
    void searchSpeed();
    void asyncSearch();
};
void TestPerf::loadAndHighlight()
{
    const QString text = makeVerilog(kLines);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("perf.v"));
    QString err;
    QVERIFY(writeTextFile(path, text, false, TextEncoding::Utf8, &err));
    QElapsedTimer t;
    t.start();
    const RawFile raw = readBytes(path, nullptr);
    const qint64 readMs = t.elapsed();
    QVERIFY2(raw.ok, qPrintable(raw.error));
    TextEncoding encoding = TextEncoding::Utf8;
    const QString decoded = decodeText(raw.data, &encoding);
    EditorWidget ed;
    ed.resize(1280, 800);
    ed.show();
    ed.setDocumentInfo(path, DocKind::Verilog);
    t.restart();
    ed.setLoadedText(decoded, raw.crlf, encoding);
    QCoreApplication::processEvents();
    const qint64 loadMs = t.elapsed();
    QVERIFY(ed.hasHighlighter());
    QVERIFY(ed.blockCount() >= kLines);
    t.restart();
    ed.rehighlightNow();
    const qint64 highlightMs = t.elapsed();
    report("read", readMs);
    report("load", loadMs, QStringLiteral("lines=%1").arg(ed.blockCount()));
    report("highlight", highlightMs);
    QVERIFY2(loadMs < 3000, qPrintable(QStringLiteral("load too slow %1")
                                           .arg(loadMs)));
    QVERIFY2(highlightMs < 250,
             qPrintable(QStringLiteral("highlight too slow %1")
                            .arg(highlightMs)));
}
void TestPerf::largeFileSkipsHighlighter()
{
    QString text;
    text.reserve(26000 * 12);
    for (int i = 0; i < 26000; ++i) {
        text += QStringLiteral("wire a;\n");
    }
    EditorWidget ed;
    ed.resize(1280, 800);
    ed.show();
    ed.setDocumentInfo(QStringLiteral("big.v"), DocKind::Verilog);
    QElapsedTimer t;
    t.start();
    ed.setLoadedText(text, false, TextEncoding::Utf8);
    const qint64 ms = t.elapsed();
    report("large_load", ms, QStringLiteral("lines=%1").arg(ed.blockCount()));
    QVERIFY(ed.isLargeMode());
    QVERIFY(!ed.hasHighlighter());
    QVERIFY2(ms < 3000, "large file load too slow");
}
void TestPerf::longSingleLine()
{
    QString text = QStringLiteral("assign x = ");
    for (int i = 0; i < 5000; ++i) {
        text += QStringLiteral("data_q[3:0] + 4'hA + ");
    }
    text += QStringLiteral("1;\n");
    QVERIFY(text.size() > 100 * 1024);
    EditorWidget ed;
    ed.resize(1280, 800);
    ed.show();
    ed.setDocumentInfo(QStringLiteral("long.v"), DocKind::Verilog);
    ed.setLoadedText(text, false, TextEncoding::Utf8);
    QElapsedTimer t;
    t.start();
    ed.rehighlightNow();
    const qint64 ms = t.elapsed();
    report("long_line_highlight", ms,
           QStringLiteral("chars=%1").arg(text.size()));
    QVERIFY2(ms < 600, "long single-line highlight too slow");
}
void TestPerf::tokenIndexBuild()
{
    const QString text = makeVerilog(kLines);
    QElapsedTimer t;
    t.start();
    TokenIndex idx;
    idx.build(text);
    const qint64 ms = t.elapsed();
    report("index", ms,
           QStringLiteral("tokens=%1 unique=%2 occ_data_q=%3")
               .arg(idx.totalTokens())
               .arg(idx.uniqueTokens())
               .arg(idx.occurrences(QStringLiteral("data_q")).size()));
    QVERIFY(idx.occurrences(QStringLiteral("data_q")).size() > 1000);
    QVERIFY2(ms < 1000, "token index build too slow");
}
void TestPerf::searchSpeed()
{
    const QString text = makeVerilog(kLines);
    QElapsedTimer t;
    t.start();
    const QVector<MatchPos> hits =
        runSearch(text, QStringLiteral("data_q"), false);
    const qint64 ms = t.elapsed();
    report("search", ms, QStringLiteral("hits=%1").arg(hits.size()));
    QVERIFY(hits.size() > 1000);
    QVERIFY2(ms < 500, "search too slow");
}
void TestPerf::asyncSearch()
{
    const QString text = makeVerilog(kLines);
    SearchService service;
    QSignalSpy spy(&service, &SearchService::found);
    QElapsedTimer t;
    t.start();
    service.search(text, QStringLiteral("always_ff"), false, 1);
    QVERIFY(spy.wait(2000));
    const qint64 ms = t.elapsed();
    const auto outcome = spy.takeFirst().at(0).value<SearchOutcome>();
    report("async_search", ms,
           QStringLiteral("hits=%1").arg(outcome.matches.size()));
    QVERIFY(outcome.matches.size() > 100);
}
QTEST_MAIN(TestPerf)
#include "test_perf.moc"
