#include <QTextBlock>
#include <QTextCursor>

#include "EditorLineHelp.h"
#include "EditorWidget.h"

namespace {
void selectedRange(QTextDocument* doc, const QTextCursor& cur, int* a, int* b)
{
    const QTextBlock first = doc->findBlock(cur.selectionStart());
    const QTextBlock last = doc->findBlock(cur.selectionEnd());
    *a = first.blockNumber();
    *b = last.blockNumber();
    if (EditorLineHelp::endsAtNextLineStart(cur, last)) {
        --(*b);
    }
}

QStringList linesBetween(QTextDocument* doc, int a, int b)
{
    QStringList lines;
    for (int line = a; line <= b; ++line) {
        lines << doc->findBlockByNumber(line).text();
    }
    return lines;
}
}  // namespace

void EditorWidget::duplicateLines(int delta)
{
    if (m_binary || delta == 0) {
        return;
    }
    clearMultiCursor();
    const QTextCursor cur = textCursor();
    int a = 0;
    int b = 0;
    selectedRange(document(), cur, &a, &b);
    const QString block =
        linesBetween(document(), a, b).join(QLatin1Char('\n'));
    const int countLines = b - a + 1;
    const EditorLineHelp::Mark mark =
        EditorLineHelp::capture(document(), cur);
    QTextCursor edit(document());
    edit.beginEditBlock();
    if (delta < 0) {
        const QTextBlock blkA = document()->findBlockByNumber(a);
        edit.setPosition(blkA.position());
        edit.insertText(block + QLatin1Char('\n'));
    } else {
        const QTextBlock blkB = document()->findBlockByNumber(b);
        const bool lastBlock = b == blockCount() - 1;
        const int endPos = lastBlock ? blkB.position() + blkB.length() - 1
                                     : blkB.position() + blkB.length();
        const QString ins = lastBlock ? QStringLiteral("\n") + block
                                      : block + QLatin1Char('\n');
        edit.setPosition(endPos);
        edit.insertText(ins);
    }
    edit.endEditBlock();
    EditorLineHelp::apply(this, mark, countLines, 0);
    refreshDecorations();
}

void EditorWidget::deleteLines()
{
    if (m_binary) {
        return;
    }
    clearMultiCursor();
    const QTextCursor cur = textCursor();
    int a = 0;
    int b = 0;
    selectedRange(document(), cur, &a, &b);
    const int count = blockCount();
    const EditorLineHelp::Mark mark =
        EditorLineHelp::capture(document(), cur);
    const QTextBlock blkA = document()->findBlockByNumber(a);
    const QTextBlock blkB = document()->findBlockByNumber(b);
    const int docEnd = document()->characterCount() - 1;
    const bool lastBlock = b == count - 1;
    int start = blkA.position();
    if (lastBlock && a > 0) {
        start = blkA.position() - 1;
    }
    int end = blkB.position() + blkB.length();
    end = qMin(end, docEnd);
    QTextCursor edit(document());
    edit.beginEditBlock();
    edit.setPosition(start);
    edit.setPosition(end, QTextCursor::KeepAnchor);
    edit.removeSelectedText();
    edit.endEditBlock();
    const int newCount = qMax(1, blockCount());
    const int targetLine = qBound(0, a, newCount - 1);
    const QTextBlock target = document()->findBlockByNumber(targetLine);
    const int col = qBound(0, mark.posCol, qMax(0, int(target.text().size())));
    QTextCursor c(target);
    c.setPosition(target.position() + col);
    setTextCursor(c);
    ensureCursorVisible();
    refreshDecorations();
}
