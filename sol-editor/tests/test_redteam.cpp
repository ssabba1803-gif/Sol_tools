#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QTextDocument>

#include "core/TextIo.h"
#include "highlight/MarkdownHighlighter.h"
#include "highlight/VerilogHighlighter.h"

namespace {
bool writeRaw(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    return f.write(data) == data.size();
}
}  // namespace

class TestRedTeam : public QObject {
    Q_OBJECT
private slots:
    void fileAttacks();
    void encodingAttacks();
    void commentAttacks();
    void markdownLongLine();
};

void TestRedTeam::fileAttacks()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString huge = dir.filePath(QStringLiteral("huge.txt"));
    QFile hf(huge);
    QVERIFY(hf.open(QIODevice::WriteOnly));
    QVERIFY(hf.resize(kMaxFileBytes + 1));
    hf.close();
    const RawFile hr = readBytes(huge, nullptr);
    QVERIFY(!hr.ok && !hr.binary);
    QVERIFY(hr.error.contains(QStringLiteral("32MB")));
    const RawFile miss =
        readBytes(dir.filePath(QStringLiteral("missing.v")), nullptr);
    QVERIFY(!miss.ok);
    QVERIFY(miss.error.contains(QStringLiteral("열 수 없습니다")));
    const QString locked = dir.filePath(QStringLiteral("locked.v"));
    QVERIFY(writeRaw(locked, QByteArray("wire a;\n")));
    QFile::setPermissions(locked, QFileDevice::Permissions());
    const RawFile lr = readBytes(locked, nullptr);
    if (QFile::exists(locked) && lr.ok) {
        QSKIP("permission checks are bypassed (running as root)");
    }
    QVERIFY(!lr.ok);
    QFile::setPermissions(locked, QFileDevice::ReadOwner
                          | QFileDevice::WriteOwner);
}

void TestRedTeam::encodingAttacks()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString utf16 = dir.filePath(QStringLiteral("u16.v"));
    const QString body = QStringLiteral("module 한글;\nendmodule\n");
    QVERIFY(writeRaw(utf16, encodeText(body, false, TextEncoding::Utf16LE)));
    const RawFile raw = readBytes(utf16, nullptr);
    QVERIFY2(raw.ok, qPrintable(raw.error));
    TextEncoding enc = TextEncoding::Utf8;
    QCOMPARE(decodeText(raw.data, &enc), body);
    QCOMPARE(enc, TextEncoding::Utf16LE);
    TextEncoding oddEnc = TextEncoding::Utf8;
    const QByteArray odd("\xFF\xFE\x41", 3);
    const QString oddText = decodeText(odd, &oddEnc);
    QCOMPARE(oddEnc, TextEncoding::Utf16LE);
    QVERIFY(oddText.size() <= 1);
    const QByteArray overlong("\xC0\xAF\xC3\x28", 4);
    TextEncoding oe = TextEncoding::Utf8;
    const QString ot = decodeText(overlong, &oe);
    QCOMPARE(encodeText(ot, false, oe), overlong);
    const QByteArray cp("\xBE\xC8\xB3\xE7", 4);
    TextEncoding ce = TextEncoding::Utf8;
    const QString korean = decodeText(cp, &ce);
    if (QStringDecoder("CP949").isValid()) {
        QCOMPARE(korean, QStringLiteral("안녕"));
        QCOMPARE(encodeText(korean, false, ce), cp);
    }
}

void TestRedTeam::commentAttacks()
{
    QString text;
    text.reserve(40000);
    for (int i = 0; i < 500; ++i) {
        text += QStringLiteral("/* /* /* nested comment %1 */\n").arg(i);
    }
    text += QStringLiteral("assign a = 1; // tail\n/* unclosed comment\n");
    for (int i = 0; i < 2000; ++i) {
        text += QStringLiteral("still comment %1\n").arg(i);
    }
    text += QStringLiteral("wire ok;\n");
    QTextDocument doc;
    doc.setPlainText(text);
    VerilogHighlighter h(&doc);
    QElapsedTimer t;
    t.start();
    h.rehighlight();
    QVERIFY(t.elapsed() < 1500);
    QTextDocument doc2;
    doc2.setPlainText(QStringLiteral(
        "assign s = \"abc\\\n"
        "wire x; /*/\n"
        "*/ wire y;\n"
        "/*/ wire z;\n"));
    VerilogHighlighter h2(&doc2);
    h2.rehighlight();
}

void TestRedTeam::markdownLongLine()
{
    QString line = QString(40000, QLatin1Char('*'))
        + QStringLiteral(" core ") + QString(40000, QLatin1Char('_'))
        + QStringLiteral(" tail [x](y) `z`");
    QTextDocument doc;
    doc.setPlainText(line);
    MarkdownHighlighter h(&doc);
    QElapsedTimer t;
    t.start();
    h.rehighlight();
    QVERIFY2(t.elapsed() < 2500,
             qPrintable(QStringLiteral("markdown long line %1ms")
                            .arg(t.elapsed())));
}

QTEST_GUILESS_MAIN(TestRedTeam)
#include "test_redteam.moc"
