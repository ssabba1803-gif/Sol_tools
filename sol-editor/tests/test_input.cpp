#include <QCoreApplication>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QTest>
#include <QWheelEvent>

#include "PerfData.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"
#include "editor/GotoBar.h"

using namespace perf;

class TestInput : public QObject {
    Q_OBJECT
private slots:
    void zoom();
    void indentAndAutoIndent();
    void decorationRefresh();
    void gotoLine();
};

void TestInput::zoom()
{
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setFontSize(EditorWidget::kDefaultFontPx);
    QCOMPARE(ed.fontSize(), 13);
    ed.setFontSize(100);
    QCOMPARE(ed.fontSize(), EditorWidget::kMaxFontPx);
    ed.setFontSize(1);
    QCOMPARE(ed.fontSize(), EditorWidget::kMinFontPx);
    QTest::keyClick(&ed, Qt::Key_0, Qt::ControlModifier);
    QCOMPARE(ed.fontSize(), EditorWidget::kDefaultFontPx);
    const QPointF gpos = ed.viewport()->mapToGlobal(QPoint(50, 50));
    QWheelEvent wheel(QPointF(50, 50), gpos, QPoint(0, 0), QPoint(0, 120),
                      Qt::NoButton, Qt::ControlModifier, Qt::NoScrollPhase,
                      false);
    QCoreApplication::sendEvent(ed.viewport(), &wheel);
    QCOMPARE(ed.fontSize(), EditorWidget::kDefaultFontPx + 1);
    QWheelEvent wheelDown(QPointF(50, 50),
                          ed.viewport()->mapToGlobal(QPoint(50, 50)),
                          QPoint(0, 0), QPoint(0, -120), Qt::NoButton,
                          Qt::ControlModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(ed.viewport(), &wheelDown);
    QCOMPARE(ed.fontSize(), EditorWidget::kDefaultFontPx);
    ed.resetFontSize();
    QCOMPARE(ed.fontSize(), EditorWidget::kDefaultFontPx);
}

void TestInput::indentAndAutoIndent()
{
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setLoadedText(QStringLiteral("always_ff @(posedge clk) begin"),
                     false, TextEncoding::Utf8);
    ed.goToLine(1);
    ed.moveCursor(QTextCursor::EndOfBlock);
    QTest::keyClick(&ed, Qt::Key_Return);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("always_ff @(posedge clk) begin\n    "));
    QTest::keyClicks(&ed, QStringLiteral("x = 1;"));
    QTest::keyClick(&ed, Qt::Key_Return);
    QCOMPARE(ed.toPlainText(),
             QStringLiteral("always_ff @(posedge clk) begin\n    x = 1;"
                            "\n    "));
    QTest::keyClick(&ed, Qt::Key_Tab);
    QCOMPARE(ed.textCursor().block().text(), QStringLiteral("        "));
    QTest::keyClick(&ed, Qt::Key_Backtab);
    QCOMPARE(ed.textCursor().block().text(), QStringLiteral("    "));
}

void TestInput::decorationRefresh()
{
    const QString text = makeVerilog(kLines);
    EditorWidget ed;
    ed.resize(1280, 800);
    ed.show();
    ed.setDocumentInfo(QStringLiteral("perf.v"), DocKind::Verilog);
    ed.setLoadedText(text, false, TextEncoding::Utf8);
    QTRY_VERIFY_WITH_TIMEOUT(
        ed.occurrences(QStringLiteral("data_q")).size() > 1000, 5000);
    QElapsedTimer t;
    t.start();
    ed.setTokenHighlight(QStringLiteral("data_q"));
    QCoreApplication::processEvents();
    const qint64 ms = t.elapsed();
    report("token_highlight", ms);
    QVERIFY2(ms < 500, "token highlight refresh too slow");
}

void TestInput::gotoLine()
{
    CodeView view;
    view.resize(900, 600);
    view.show();
    EditorWidget* ed = view.editor();
    QString text;
    for (int i = 0; i < 60; ++i) {
        text += QStringLiteral("line %1\n").arg(i + 1);
    }
    ed->setLoadedText(text, false, TextEncoding::Utf8);
    ed->goToLine(1);
    QTest::keyClick(ed, Qt::Key_G, Qt::ControlModifier);
    QVERIFY(view.gotoBar()->isVisible());
    auto* field = view.gotoBar()->findChild<QLineEdit*>(
        QStringLiteral("gotoField"));
    QVERIFY(field != nullptr);
    field->clear();
    QTest::keyClicks(field, QStringLiteral("42"));
    QTest::keyClick(field, Qt::Key_Return);
    QTRY_COMPARE(ed->cursorLine(), 41);
    QVERIFY(!view.gotoBar()->isVisible());
    QTest::keyClick(ed, Qt::Key_G, Qt::ControlModifier);
    QVERIFY(view.gotoBar()->isVisible());
    QTest::keyClick(view.gotoBar()->findChild<QLineEdit*>(
                        QStringLiteral("gotoField")),
                    Qt::Key_Escape);
    QVERIFY(!view.gotoBar()->isVisible());
}

QTEST_MAIN(TestInput)
#include "test_input.moc"
