#include "HighlighterFactory.h"

#include "MakefileHighlighter.h"
#include "MarkdownHighlighter.h"
#include "VerilogHighlighter.h"

QSyntaxHighlighter* createHighlighter(DocKind kind, QTextDocument* doc)
{
    switch (kind) {
    case DocKind::Verilog:
        return new VerilogHighlighter(doc);
    case DocKind::Makefile:
        return new MakefileHighlighter(doc);
    case DocKind::Markdown:
        return new MarkdownHighlighter(doc);
    case DocKind::Plain:
        break;
    }
    return nullptr;
}
