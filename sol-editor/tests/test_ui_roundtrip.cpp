#include <QApplication>
#include <QFile>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTextCursor>

#include "core/Settings.h"
#include "core/Shortcuts.h"
#include "core/TextIo.h"
#include "core/Theme.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "ui/MainWindow.h"
#include "ui/TabBar.h"

namespace {
void appendText(EditorWidget* ed, const QString& text)
{
    QTextCursor c(ed->document());
    c.movePosition(QTextCursor::End);
    c.insertText(text);
    ed->setTextCursor(c);
}
}  // namespace

class TestUiRoundtrip : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void encodingRoundTrip();
    void rapidTabsAndResize();
};

void TestUiRoundtrip::initTestCase()
{
    Theme::apply(*qApp);
    resetActionKeys();
}

void TestUiRoundtrip::encodingRoundTrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow win; win.resize(1100, 720);
    win.show(); QVERIFY(QTest::qWaitForWindowExposed(&win));
    QString err; int tabs = 0;
    if (QStringDecoder("CP949").isValid()) {
        const QString p = dir.filePath(QStringLiteral("cp.v"));
        QVERIFY(writeTextFile(p, QStringLiteral("module 한글;\n"), false,
                              TextEncoding::Cp949, &err));
        win.openFileAsync(p);
        ++tabs;
        QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), tabs, 3000);
        EditorWidget* ed = win.currentView()->editor();
        QCOMPARE(ed->toPlainText(), QStringLiteral("module 한글;\n"));
        QCOMPARE(ed->encoding(), TextEncoding::Cp949);
        appendText(ed, QStringLiteral("// 끝\n"));
        QVERIFY(win.saveView(win.currentView()));
        const RawFile raw = readBytes(p, nullptr);
        TextEncoding enc = TextEncoding::Utf8;
        QCOMPARE(decodeText(raw.data, &enc),
                 QStringLiteral("module 한글;\n// 끝\n"));
        QCOMPARE(enc, TextEncoding::Cp949);
    }
    const QString le = dir.filePath(QStringLiteral("le.v"));
    QVERIFY(writeTextFile(le, QStringLiteral("wire a;\n"), false,
                          TextEncoding::Utf16LE, &err));
    win.openFileAsync(le);
    ++tabs;
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), tabs, 3000);
    EditorWidget* led = win.currentView()->editor();
    QCOMPARE(led->encoding(), TextEncoding::Utf16LE);
    appendText(led, QStringLiteral("// b\n"));
    QVERIFY(win.saveView(win.currentView()));
    RawFile lraw = readBytes(le, nullptr);
    QVERIFY(lraw.data.startsWith("\xFF\xFE"));
    TextEncoding lenc = TextEncoding::Utf8;
    QCOMPARE(decodeText(lraw.data, &lenc),
             QStringLiteral("wire a;\n// b\n"));
    QCOMPARE(lenc, TextEncoding::Utf16LE);
    const QString bom = dir.filePath(QStringLiteral("bom.v"));
    QFile bf(bom);
    QVERIFY(bf.open(QIODevice::WriteOnly));
    bf.write(QByteArray("\xEF\xBB\xBF", 3) + QByteArray("a\r\nb\r\n"));
    bf.close();
    win.openFileAsync(bom);
    ++tabs;
    QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), tabs, 3000);
    EditorWidget* bed = win.currentView()->editor();
    QCOMPARE(bed->encoding(), TextEncoding::Utf8Bom);
    QVERIFY(bed->isCrlf());
    QCOMPARE(bed->toPlainText(), QStringLiteral("a\nb\n"));
    appendText(bed, QStringLiteral("c\n"));
    QVERIFY(win.saveView(win.currentView()));
    RawFile braw = readBytes(bom, nullptr);
    QVERIFY(braw.data.startsWith("\xEF\xBB\xBF"));
    QCOMPARE(braw.data.count("\r\n"), 3);
    TextEncoding benc = TextEncoding::Utf8;
    QCOMPARE(decodeText(braw.data, &benc), QStringLiteral("a\nb\nc\n"));
    QCOMPARE(benc, TextEncoding::Utf8Bom);
}

void TestUiRoundtrip::rapidTabsAndResize()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QStringList files;
    for (int i = 0; i < 6; ++i) {
        const QString p = dir.filePath(QStringLiteral("t%1.v").arg(i));
        QFile f(p);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray("module t;\nassign a = b; // c\nendmodule\n"));
        f.close();
        files.append(p);
    }
    MainWindow win; win.resize(1000, 700);
    win.show(); QVERIFY(QTest::qWaitForWindowExposed(&win));
    for (int i = 0; i < files.size(); ++i) {
        win.openFileAsync(files.at(i));
        QTRY_COMPARE_WITH_TIMEOUT(win.tabCount(), i + 1, 3000);
    }
    for (int i = 0; i < 60; ++i) {
        win.activateTab(i % files.size());
        win.resize(880 + (i % 4) * 120, 600 + (i % 3) * 80);
        QCoreApplication::processEvents();
        CodeView* view = win.currentView();
        QVERIFY(view != nullptr);
        EditorWidget* ed = view->editor();
        ed->setFontSize(9 + (i % 12));
        QScrollBar* vb = ed->verticalScrollBar();
        vb->setValue((i * 7) % qMax(1, vb->maximum()));
        QCoreApplication::processEvents();
    }
    int guard = 0;
    while (win.tabCount() > 0 && guard < 20) {
        const bool ok = QMetaObject::invokeMethod(
            win.tabBar(), "closeClicked", Q_ARG(int, 0));
        QVERIFY(ok);
        QCoreApplication::processEvents();
        ++guard;
    }
    QCOMPARE(win.tabCount(), 0);
    QVERIFY(win.currentView() == nullptr);
    QCOMPARE(win.windowTitle(), QStringLiteral("Sol Editor"));
}

QTEST_MAIN(TestUiRoundtrip)
#include "test_ui_roundtrip.moc"
