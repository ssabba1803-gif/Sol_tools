#include <QTest>

#include "core/WhitespaceSelect.h"
#include "editor/EditorWidget.h"

class TestWhitespaceSelect : public QObject {
    Q_OBJECT
private slots:
    void runAt();
    void doubleClickWhitespace();
    void doubleClickIdentifier();
};

void TestWhitespaceSelect::runAt() {
    int start = -1;
    int len = -1;
    const QString line = QStringLiteral("wire  clk;");
    QVERIFY(whitespaceRunAt(line, 4, &start, &len));
    QCOMPARE(start, 4);
    QCOMPARE(len, 2);
    QVERIFY(whitespaceRunAt(line, 5, &start, &len));
    QCOMPARE(start, 4);
    QCOMPARE(len, 2);
    QVERIFY(!whitespaceRunAt(line, 0, &start, &len));
    QVERIFY(!whitespaceRunAt(line, 6, &start, &len));
    QVERIFY(!whitespaceRunAt(line, -1, &start, &len));
    QVERIFY(!whitespaceRunAt(line, line.size(), &start, &len));
    const QString tabs = QStringLiteral("\t \tsig");
    QVERIFY(whitespaceRunAt(tabs, 1, &start, &len));
    QCOMPARE(start, 0);
    QCOMPARE(len, 3);
    QVERIFY(!whitespaceRunAt(QStringLiteral("   "), 3, &start, &len));
    QVERIFY(whitespaceRunAt(QStringLiteral("   "), 2, &start, &len));
    QCOMPARE(len, 3);
}

void TestWhitespaceSelect::doubleClickWhitespace() {
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setLoadedText(QStringLiteral("wire  clk;\n"), false,
                     TextEncoding::Utf8);
    ed.setTokenHighlight(QStringLiteral("clk"));
    QTextCursor c(ed.document());
    c.setPosition(5);
    ed.setTextCursor(c);
    const QRect cr = ed.cursorRect();
    QTest::mouseDClick(ed.viewport(), Qt::LeftButton, {}, cr.center());
    QCOMPARE(ed.textCursor().selectedText(), QStringLiteral("  "));
    QVERIFY(ed.tokenHighlight().isEmpty());
}

void TestWhitespaceSelect::doubleClickIdentifier() {
    EditorWidget ed;
    ed.resize(640, 420);
    ed.show();
    ed.setLoadedText(QStringLiteral("wire clk;\n"), false,
                     TextEncoding::Utf8);
    QTRY_VERIFY_WITH_TIMEOUT(!ed.occurrences(QStringLiteral("clk")).isEmpty(),
                             3000);
    QTextCursor c(ed.document());
    c.setPosition(5);
    ed.setTextCursor(c);
    const QRect cr = ed.cursorRect();
    QTest::mouseDClick(ed.viewport(), Qt::LeftButton, {}, cr.center());
    QCOMPARE(ed.tokenHighlight(), QStringLiteral("clk"));
    QCOMPARE(ed.textCursor().selectedText(), QStringLiteral("clk"));
}

QTEST_MAIN(TestWhitespaceSelect)
#include "test_whitespace_select.moc"
