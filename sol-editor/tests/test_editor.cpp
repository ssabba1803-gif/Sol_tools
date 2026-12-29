#include <QClipboard>
#include <QGuiApplication>
#include <QSignalSpy>
#include <QTest>

#include "editor/EditorWidget.h"
#include "core/HighlightColors.h"

class TestEditor : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void lineCopyCut();
    void cursorAndGoto();
    void tokenHighlights();
    void boxHighlights();
    void doubleClickToken();
};

void TestEditor::initTestCase()
{
    EditorWidget prepare;
    prepare.setFontSize(EditorWidget::kDefaultFontPx);
}

void TestEditor::lineCopyCut()
{
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setDocumentInfo(QStringLiteral("t.v"), DocKind::Plain);
    ed.setLoadedText(QStringLiteral("alpha\nbeta\ngamma\n"), false,
                     TextEncoding::Utf8);
    ed.goToLine(2);
    QTest::keyClick(&ed, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("beta\n"));
    QCOMPARE(ed.toPlainText(), QStringLiteral("alpha\nbeta\ngamma\n"));
    ed.goToLine(3);
    QTest::keyClick(&ed, Qt::Key_X, Qt::ControlModifier);
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("gamma\n"));
    QCOMPARE(ed.toPlainText(), QStringLiteral("alpha\nbeta\n"));
    QVERIFY(ed.document()->isModified());
}

void TestEditor::cursorAndGoto()
{
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setLoadedText(QStringLiteral("one\ntwo\nthree\n"), false,
                     TextEncoding::Utf8);
    QSignalSpy spy(&ed, &EditorWidget::cursorMoved);
    ed.goToLine(2);
    QCOMPARE(ed.cursorLine(), 1);
    QCOMPARE(ed.cursorColumn(), 0);
    ed.goToLine(999);
    QCOMPARE(ed.cursorLine(), ed.blockCount() - 1);
    QVERIFY(spy.count() >= 2);
}

void TestEditor::tokenHighlights()
{
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setLoadedText(QStringLiteral(
        "wire clk;\n"
        "assign clk = clk_div;\n"
        "always_ff @(posedge clk) clk <= 0;\n"), false, TextEncoding::Utf8);
    QTRY_VERIFY_WITH_TIMEOUT(ed.occurrences(QStringLiteral("clk")).size() == 4,
                             3000);
    QCOMPARE(ed.occurrences(QStringLiteral("clk_div")).size(), 1);
    QSignalSpy spy(&ed, &EditorWidget::tokenHighlighted);
    ed.setTokenHighlight(QStringLiteral("clk"));
    QCOMPARE(ed.tokenHighlight(), QStringLiteral("clk"));
    QVERIFY(spy.count() >= 1);
    QCOMPARE(spy.last().at(0).toString(), QStringLiteral("clk"));
    QCOMPARE(spy.last().at(1).toInt(), 4);
    ed.setTokenHighlight(QString());
    QVERIFY(ed.tokenHighlight().isEmpty());
}

void TestEditor::boxHighlights()
{
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setLoadedText(QStringLiteral("clk rst_n data_q\nclk rst_n\n"),
                     false, TextEncoding::Utf8);
    QTRY_VERIFY_WITH_TIMEOUT(!ed.occurrences(QStringLiteral("clk")).isEmpty(),
                             3000);
    ed.addBoxHighlight(QStringLiteral("clk"), BoxColor::Yellow);
    ed.addBoxHighlight(QStringLiteral("rst_n"), BoxColor::Sky);
    ed.addBoxHighlight(QStringLiteral("data_q"), BoxColor::Green);
    QCOMPARE(ed.boxHighlights().size(), 3);
    QVERIFY(ed.hasBoxHighlight(QStringLiteral("clk")));
    ed.addBoxHighlight(QStringLiteral("clk"), BoxColor::Pink);
    QCOMPARE(ed.boxHighlights().size(), 3);
    QVERIFY(ed.hasBoxHighlight(QStringLiteral("clk")));
    ed.removeBoxHighlight(QStringLiteral("rst_n"));
    QCOMPARE(ed.boxHighlights().size(), 2);
    QVERIFY(!ed.hasBoxHighlight(QStringLiteral("rst_n")));
    ed.clearBoxHighlights();
    QVERIFY(ed.boxHighlights().isEmpty());
    ed.addBoxHighlight(QString(), BoxColor::Orange);
    QVERIFY(ed.boxHighlights().isEmpty());
}

void TestEditor::doubleClickToken()
{
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setLoadedText(QStringLiteral("wire clk;\nassign clk = 0;\n"),
                     false, TextEncoding::Utf8);
    QTRY_VERIFY_WITH_TIMEOUT(!ed.occurrences(QStringLiteral("clk")).isEmpty(),
                             3000);
    QTextCursor c(ed.document());
    c.setPosition(5);
    ed.setTextCursor(c);
    const QRect cr = ed.cursorRect();
    QTest::mouseDClick(ed.viewport(), Qt::LeftButton, {}, cr.center());
    QCOMPARE(ed.tokenHighlight(), QStringLiteral("clk"));
}

QTEST_MAIN(TestEditor)
#include "test_editor.moc"
