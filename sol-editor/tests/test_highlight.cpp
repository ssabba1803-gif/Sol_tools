#include <QTest>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>
#include "highlight/HighlighterFactory.h"
#include "highlight/MakefileHighlighter.h"
#include "highlight/MarkdownHighlighter.h"
#include "highlight/VerilogHighlighter.h"
namespace {
QColor colorAt(const QTextDocument& doc, int line, int col)
{
    const QTextBlock blk = doc.findBlockByNumber(line);
    if (!blk.isValid() || !blk.layout()) {
        return QColor();
    }
    const auto ranges = blk.layout()->formats();
    for (const QTextLayout::FormatRange& fr : ranges) {
        if (col >= fr.start && col < fr.start + fr.length) {
            return fr.format.foreground().color();
        }
    }
    return QColor();
}

bool isBoldAt(const QTextDocument& doc, int line, int col)
{
    const QTextBlock blk = doc.findBlockByNumber(line);
    const auto ranges = blk.layout()->formats();
    for (const QTextLayout::FormatRange& fr : ranges) {
        if (col >= fr.start && col < fr.start + fr.length) {
            return fr.format.fontWeight() == QFont::Bold;
        }
    }
    return false;
}
}  // namespace

class TestHighlight : public QObject {
    Q_OBJECT
private slots:
    void verilog();
    void makefile();
    void markdown();
    void factory();
};

void TestHighlight::verilog()
{
    const QColor comment(QStringLiteral("#636775"));
    const QColor keyword(QStringLiteral("#569CD6"));
    const QColor type(QStringLiteral("#4EC9B0"));
    const QColor number(QStringLiteral("#B5CEA8"));
    const QColor str(QStringLiteral("#CE9178"));
    const QColor preproc(QStringLiteral("#C586C0"));
    QTextDocument doc;
    doc.setPlainText(QStringLiteral(
        "// comment line\n"
        "module foo (input logic clk, output wire [3:0] d);\n"
        "  assign d = 4'hF; // tail\n"
        "  `define WIDTH 8\n"
        "  assign msg = \"hi\";\n"
        "  /* block\n"
        "     still comment */\n"
        "endmodule\n"));
    VerilogHighlighter h(&doc);
    h.rehighlight();
    QCOMPARE(colorAt(doc, 0, 4), comment);
    QCOMPARE(colorAt(doc, 1, 1), keyword);
    QCOMPARE(colorAt(doc, 1, 12), type);
    QCOMPARE(colorAt(doc, 1, 18), type);
    QCOMPARE(colorAt(doc, 1, 31), type);
    QCOMPARE(colorAt(doc, 2, 3), keyword);
    QCOMPARE(colorAt(doc, 2, 13), number);
    QCOMPARE(colorAt(doc, 2, 22), comment);
    QCOMPARE(colorAt(doc, 3, 4), preproc);
    QCOMPARE(colorAt(doc, 4, 18), str);
    QCOMPARE(colorAt(doc, 6, 10), comment);
    QCOMPARE(colorAt(doc, 7, 0), keyword);
}

void TestHighlight::makefile()
{
    const QColor comment(QStringLiteral("#636775"));
    const QColor keyword(QStringLiteral("#569CD6"));
    const QColor var(QStringLiteral("#9CDCFE"));
    const QColor target(QStringLiteral("#DCDCAA"));
    const QColor command(QStringLiteral("#4EC9B0"));
    QTextDocument doc;
    doc.setPlainText(QStringLiteral(
        "# header comment\n"
        "CC := gcc\n"
        "all: $(TARGET)\n"
        "\trm -rf build # clean\n"
        "\t$(CC) -o $@ $<\n"
        "ifeq ($(DEBUG),1)\n"
        "endif\n"));
    MakefileHighlighter h(&doc);
    h.rehighlight();
    QCOMPARE(colorAt(doc, 0, 3), comment);
    QCOMPARE(colorAt(doc, 1, 0), var);
    QCOMPARE(colorAt(doc, 1, 3), keyword);
    QCOMPARE(colorAt(doc, 2, 0), target);
    QCOMPARE(colorAt(doc, 2, 6), var);
    QCOMPARE(colorAt(doc, 3, 1), command);
    QCOMPARE(colorAt(doc, 3, 14), comment);
    QCOMPARE(colorAt(doc, 4, 2), var);
    QCOMPARE(colorAt(doc, 5, 1), keyword);
}

void TestHighlight::markdown()
{
    const QColor heading(QStringLiteral("#569CD6"));
    const QColor bold(QStringLiteral("#E8E8F0"));
    const QColor code(QStringLiteral("#CE9178"));
    const QColor marker(QStringLiteral("#6796E6"));
    const QColor link(QStringLiteral("#4EC9B0"));
    QTextDocument doc;
    doc.setPlainText(QStringLiteral(
        "# Title\n"
        "plain **bold** and `code` text\n"
        "```verilog\n"
        "assign x = 1;\n"
        "```\n"
        "- item\n"
        "[link](https://example.com)\n"));
    MarkdownHighlighter h(&doc);
    h.rehighlight();
    QCOMPARE(colorAt(doc, 0, 2), heading);
    QVERIFY(isBoldAt(doc, 0, 2));
    QCOMPARE(colorAt(doc, 1, 9), bold);
    QVERIFY(isBoldAt(doc, 1, 9));
    QCOMPARE(colorAt(doc, 1, 22), code);
    QCOMPARE(colorAt(doc, 2, 3), code);
    QCOMPARE(colorAt(doc, 3, 0), code);
    QCOMPARE(colorAt(doc, 5, 0), marker);
    QCOMPARE(colorAt(doc, 6, 1), link);
}

void TestHighlight::factory()
{
    QTextDocument doc;
    QSyntaxHighlighter* v = createHighlighter(DocKind::Verilog, &doc);
    QVERIFY(dynamic_cast<VerilogHighlighter*>(v) != nullptr);
    QVERIFY(createHighlighter(DocKind::Makefile, &doc) != nullptr);
    QVERIFY(createHighlighter(DocKind::Markdown, &doc) != nullptr);
    QVERIFY(createHighlighter(DocKind::Plain, &doc) == nullptr);
}

QTEST_MAIN(TestHighlight)
#include "test_highlight.moc"
