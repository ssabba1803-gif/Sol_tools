#include <QDir>
#include <QFile>
#include <QStringEncoder>
#include <QTemporaryDir>
#include <QTest>

#include <limits>

#include "core/FolderSearch.h"
#include "core/ParamEval.h"
#include "core/TextIo.h"

#ifdef Q_OS_UNIX
#include <sys/stat.h>
#endif

class TestP1Stability : public QObject {
    Q_OBJECT
private slots:
    void readBytesGuards();
    void losslessChecks();
    void mixedNewlines();
    void decodeErrorDetect();
    void paramEvalLimits();
    void folderSearchCancel();
};
void TestP1Stability::readBytesGuards()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("a.txt"));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("hello\n");
    f.close();
    const RawFile ok = readBytes(path, nullptr);
    QVERIFY(ok.ok && ok.data == QByteArray("hello\n"));
#ifdef Q_OS_UNIX
    const QString fifo = dir.filePath(QStringLiteral("pipe"));
    QCOMPARE(::mkfifo(fifo.toLocal8Bit().constData(), 0600), 0);
    const RawFile pr = readBytes(fifo, nullptr);
    QVERIFY(!pr.ok && pr.error.contains(QStringLiteral("일반 파일")));
#endif
}
void TestP1Stability::losslessChecks()
{
    QString detail;
    QVERIFY(textEncodesLosslessly(QStringLiteral("ascii"), false,
                                  TextEncoding::Latin1, &detail));
    QVERIFY(!textEncodesLosslessly(QStringLiteral("한글"), false,
                                   TextEncoding::Latin1, &detail));
    QVERIFY(!detail.isEmpty());
    if (QStringEncoder("CP949").isValid()) {
        QVERIFY(textEncodesLosslessly(QStringLiteral("한글"), false,
                                      TextEncoding::Cp949, &detail));
        QVERIFY(!textEncodesLosslessly(QStringLiteral("한글😀"), false,
                                       TextEncoding::Cp949, &detail));
        bool lossy = false;
        encodeText(QStringLiteral("한글😀"), false, TextEncoding::Cp949,
                   nullptr, &lossy);
        QVERIFY(lossy);
        bool okLossy = false;
        encodeText(QStringLiteral("한글"), false, TextEncoding::Cp949,
                   nullptr, &okLossy);
        QVERIFY(!okLossy);
    }
}
void TestP1Stability::mixedNewlines()
{
    const QByteArray raw("a\r\nb\nc\r\n");
    TextEncoding enc = TextEncoding::Utf8;
    TextMeta meta;
    const QString text = decodeText(raw, &enc, &meta);
    QCOMPARE(text, QStringLiteral("a\nb\nc\n"));
    QVERIFY(meta.mixedNewlines);
    QCOMPARE(meta.lineEndings, (QVector<bool>{true, false, true}));
    QCOMPARE(encodeText(text, true, enc, &meta.lineEndings), raw);
    TextMeta uniform;
    decodeText(QByteArray("a\r\nb\r\n"), &enc, &uniform);
    QVERIFY(!uniform.mixedNewlines && uniform.lineEndings.isEmpty());
}
void TestP1Stability::decodeErrorDetect()
{
    TextEncoding enc = TextEncoding::Utf8;
    TextMeta meta;
    QByteArray bad("\xEF\xBB\xBF", 3);
    bad.append("\xC3\x28", 2);  // invalid UTF-8 after a UTF-8 BOM
    decodeText(bad, &enc, &meta);
    QCOMPARE(enc, TextEncoding::Utf8Bom);
    QVERIFY(meta.decodeError);
    TextMeta clean;
    decodeText(QByteArray("\xEF\xBB\xBFhi"), &enc, &clean);
    QVERIFY(!clean.decodeError);
    TextMeta fallback;
    decodeText(QByteArray("\xC3\x28ok", 4), &enc, &fallback);
    QVERIFY(!fallback.decodeError);
}
void TestP1Stability::paramEvalLimits()
{
    QHash<QString, qint64> env;
    env.insert(QStringLiteral("A"), 8);
    QVERIFY(ParamEval::eval(QStringLiteral("A * 4 + 1"), env).ok);
    QString deep = QStringLiteral("1");
    for (int i = 0; i < 200; ++i) {
        deep = QStringLiteral("(") + deep + QStringLiteral(")");
    }
    QVERIFY(!ParamEval::eval(deep, env).ok);
    QCOMPARE(ParamEval::eval(QStringLiteral("((((1+1))))"), env).value, 2);
    QString negs;
    for (int i = 0; i < 200; ++i) {
        negs += QLatin1Char('-');
    }
    QVERIFY(!ParamEval::eval(negs + QStringLiteral("1"), env).ok);
    env.insert(QStringLiteral("MAX"), std::numeric_limits<qint64>::max());
    env.insert(QStringLiteral("MIN"), std::numeric_limits<qint64>::min());
    QVERIFY(!ParamEval::eval(QStringLiteral("MAX + 1"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("MIN - 1"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("MIN / -1"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("MIN % -1"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("MIN * -1"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("-MIN"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("1 << 63"), env).ok);
    QVERIFY(!ParamEval::eval(QStringLiteral("MAX << 1"), env).ok);
    QCOMPARE(ParamEval::eval(QStringLiteral("1 << 62"), env).value,
             qint64(1) << 62);
    QCOMPARE(ParamEval::eval(QStringLiteral("MAX + 0"), env).value,
             std::numeric_limits<qint64>::max());
    QCOMPARE(ParamEval::eval(QStringLiteral("MIN + 1"), env).value,
             std::numeric_limits<qint64>::min() + 1);
}
void TestP1Stability::folderSearchCancel()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QFile f(dir.filePath(QStringLiteral("a.v")));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("clk rst_n\n");
    f.close();
    auto cancel = makeCancelFlag(); cancel->store(true);
    const FolderSearchOutcome out = searchFolderSync(
        dir.path(), QStringLiteral("clk"), false, cancel);
    QVERIFY(out.canceled);
    const FolderSearchOutcome normal = searchFolderSync(
        dir.path(), QStringLiteral("clk"), false, nullptr);
    QVERIFY(!normal.canceled);
    QCOMPARE(normal.totalMatches, 1);
}

QTEST_GUILESS_MAIN(TestP1Stability)
#include "test_p1_stability.moc"
