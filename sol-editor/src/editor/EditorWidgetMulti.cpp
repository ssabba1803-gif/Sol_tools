#include "EditorWidget.h"

#include <QTextBlock>
#include <algorithm>

namespace {
bool caretLess(const MultiCaret& a, const MultiCaret& b)
{
    if (a.line != b.line) {
        return a.line < b.line;
    }
    return a.col < b.col;
}

bool caretSame(const MultiCaret& a, const MultiCaret& b)
{
    return a.line == b.line && a.col == b.col;
}

void sortUnique(QVector<MultiCaret>& carets)
{
    std::sort(carets.begin(), carets.end(), caretLess);
    carets.erase(std::unique(carets.begin(), carets.end(), caretSame),
                 carets.end());
}
}  // namespace

QVector<MultiCaret> EditorWidget::allCarets() const
{
    QVector<MultiCaret> all = m_multi;
    const QTextCursor c = textCursor();
    MultiCaret primary{ c.blockNumber(), c.positionInBlock(), 0 };
    const int selStart = c.selectionStart();
    const int selEnd = c.selectionEnd();
    const QTextBlock sb = document()->findBlock(selStart);
    const bool single = c.hasSelection()
        && sb == document()->findBlock(selEnd);
    if (single) {
        primary.line = sb.blockNumber();
        primary.col = selStart - sb.position();
        primary.len = selEnd - selStart;
    }
    all.append(primary);
    sortUnique(all);
    return all;
}

int EditorWidget::caretPosition(const MultiCaret& c) const
{
    const QTextBlock blk = document()->findBlockByNumber(c.line);
    if (!blk.isValid()) {
        return 0;
    }
    return blk.position() + qBound(0, c.col, int(blk.text().size()));
}

QVector<MultiCaret> EditorWidget::caretsFromPositions(
    const QVector<int>& positions) const
{
    QVector<MultiCaret> out;
    const int maxPos = qMax(0, document()->characterCount() - 1);
    out.reserve(positions.size());
    for (int pos : positions) {
        const int p = qBound(0, pos, maxPos);
        const QTextBlock blk = document()->findBlock(p);
        out.append({ blk.blockNumber(), p - blk.position(), 0 });
    }
    sortUnique(out);
    return out;
}

void EditorWidget::setAllCarets(QVector<MultiCaret> carets)
{
    sortUnique(carets);
    m_multi.clear();
    if (carets.isEmpty()) {
        refreshDecorations();
        return;
    }
    const MultiCaret primary = carets.takeLast();
    m_multi = carets;
    refreshDecorations();
    viewport()->update();
    const QTextBlock blk = document()->findBlockByNumber(primary.line);
    const bool valid = blk.isValid();
    if (!valid) {
        return;
    }
    QTextCursor c(blk);
    const int maxCol = qMax(0, int(blk.text().size()));
    const int col = qBound(0, primary.col, maxCol);
    const int len = qBound(0, primary.len, maxCol - col);
    c.setPosition(blk.position() + col);
    c.setPosition(blk.position() + col + len, QTextCursor::KeepAnchor);
    setTextCursor(c);
}

void EditorWidget::selectColumnBlock(int anchorLine, int anchorCol,
                                     int curLine)
{
    const int count = blockCount();
    if (count <= 0) {
        return;
    }
    const int lo = qBound(0, qMin(anchorLine, curLine), count - 1);
    const int hi = qBound(0, qMax(anchorLine, curLine), count - 1);
    QVector<MultiCaret> all;
    all.reserve(hi - lo + 1);
    for (int line = lo; line <= hi; ++line) {
        const QTextBlock blk = document()->findBlockByNumber(line);
        all.append({ line, qBound(0, anchorCol, int(blk.text().size())), 0 });
    }
    setAllCarets(all);
}

void EditorWidget::clearMultiCursor()
{
    if (m_multi.isEmpty()) {
        return;
    }
    m_multi.clear();
    refreshDecorations();
    viewport()->update();
}
