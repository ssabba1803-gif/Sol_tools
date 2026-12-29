#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "core/HighlightColors.h"
#include "core/TextIo.h"

class TestIo : public QObject {
    Q_OBJECT
private slots:
    void utf8AndBom();
    void cp949AndUtf16();
    void invalidBytesLossless();
    void binaryBasics();
    void colors();
};

void TestIo::utf8AndBom()
{
    QCOMPARE(encodeText(QStringLiteral("a\nb"), true, TextEncoding::Utf8),
             QByteArray("a\r\nb"));
    TextEncoding enc = TextEncoding::Latin1;
    QCOMPARE(decodeText(QByteArray("x\r\ny\r\n"), &enc),
             QStringLiteral("x\ny\n"));
    QCOMPARE(enc, TextEncoding::Utf8);
    QCOMPARE(decodeText(QByteArray("\xEF\xBB\xBFhi"), &enc),
             QStringLiteral("hi"));
    QCOMPARE(enc, TextEncoding::Utf8Bom);
    const QByteArray bom = encodeText(QStringLiteral("hi\n"), false, enc);
    QVERIFY(bom.startsWith("\xEF\xBB\xBF"));
    QCOMPARE(decodeText(bom, &enc), QStringLiteral("hi\n"));
}

void TestIo::cp949AndUtf16()
{
    const QByteArray cp("\xBE\xC8\xB3\xE7\xC7\xCF\xBC\xBC\xBF\xE4", 10);
    TextEncoding enc = TextEncoding::Utf8;
    const QString korean = decodeText(cp, &enc);
    if (QStringDecoder("CP949").isValid()) {
        QCOMPARE(korean, QStringLiteral("안녕하세요"));
        QCOMPARE(enc, TextEncoding::Cp949);
        QCOMPARE(encodeText(korean, false, enc), cp);
    }
    const QString src = QStringLiteral("module 한글\nendmodule\n");
    const QByteArray le = encodeText(src, false, TextEncoding::Utf16LE);
    QVERIFY(le.startsWith("\xFF\xFE"));
    QCOMPARE(decodeText(le, &enc), src);
    QCOMPARE(enc, TextEncoding::Utf16LE);
    const QByteArray be = encodeText(src, false, TextEncoding::Utf16BE);
    QVERIFY(be.startsWith("\xFE\xFF"));
    QCOMPARE(decodeText(be, &enc), src);
    QCOMPARE(enc, TextEncoding::Utf16BE);
    QCOMPARE(encodeText(src, false, TextEncoding::Utf8Bom),
             QByteArray("\xEF\xBB\xBF") + src.toUtf8());
}

void TestIo::invalidBytesLossless()
{
    const QByteArray bad("\xC3\x28ok", 4);
    TextEncoding enc = TextEncoding::Utf8;
    const QString s = decodeText(bad, &enc);
    QCOMPARE(s, QString::fromLatin1(bad));
    QCOMPARE(enc, TextEncoding::Latin1);
    QCOMPARE(encodeText(s, false, enc), bad);
}

void TestIo::binaryBasics()
{
    QVERIFY(isBinaryExtension(QStringLiteral("a.pptx")));
    QVERIFY(isBinaryExtension(QStringLiteral("X.EXE")));
    QVERIFY(!isBinaryExtension(QStringLiteral("top.v")));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString ppt = dir.filePath(QStringLiteral("deck.pptx"));
    QFile pf(ppt);
    QVERIFY(pf.open(QIODevice::WriteOnly));
    pf.write(QByteArray("PK\x03\x04\x00\x00stub", 11));
    pf.close();
    const RawFile pr = readBytes(ppt, nullptr);
    QVERIFY(!pr.ok);
    QVERIFY(pr.binary);
    QVERIFY(pr.error.contains(QStringLiteral("바이너리")));
    const QString nul = dir.filePath(QStringLiteral("raw.v"));
    QFile nf(nul);
    QVERIFY(nf.open(QIODevice::WriteOnly));
    nf.write(QByteArray("ab\0cd", 5));
    nf.close();
    const RawFile nr = readBytes(nul, nullptr);
    QVERIFY(!nr.ok && nr.binary);
    const RawFile miss =
        readBytes(dir.filePath(QStringLiteral("nope.v")), nullptr);
    QVERIFY(!miss.ok && !miss.binary);
}

void TestIo::colors()
{
    QCOMPARE(boxColors().size(), 6);
    QCOMPARE(boxColorValue(BoxColor::Yellow),
             QColor(QStringLiteral("#F2D248")));
    QCOMPARE(boxColorValue(BoxColor::Sky), QColor(QStringLiteral("#5CC8F5")));
    QCOMPARE(boxColorValue(BoxColor::Green), QColor(QStringLiteral("#7DD87D")));
    QCOMPARE(boxColorValue(BoxColor::Pink), QColor(QStringLiteral("#F57CB5")));
    QCOMPARE(boxColorValue(BoxColor::Purple),
             QColor(QStringLiteral("#A78BFA")));
    QCOMPARE(boxColorValue(BoxColor::Orange),
             QColor(QStringLiteral("#F39C4A")));
    QCOMPARE(boxColorName(BoxColor::Yellow), QStringLiteral("노랑"));
    QCOMPARE(boxColorName(BoxColor::Purple), QStringLiteral("보라"));
}

QTEST_GUILESS_MAIN(TestIo)
#include "test_io.moc"
