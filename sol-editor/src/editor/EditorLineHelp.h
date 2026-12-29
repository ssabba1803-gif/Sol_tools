#pragma once

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "EditorWidget.h"

// Cursor/selection helpers for whole-line edit operations.
namespace EditorLineHelp {
struct Mark {
    int anchorLine = 0;
    int anchorCol = 0;
    int posLine = 0;
    int posCol = 0;
};

inline Mark capture(const QTextDocument* doc, const QTextCursor& c)
{
    const QTextBlock ab = doc->findBlock(c.anchor());
    const QTextBlock pb = doc->findBlock(c.position());
    Mark m;
    m.anchorLine = ab.blockNumber();
    m.anchorCol = c.anchor() - ab.position();
    m.posLine = pb.blockNumber();
    m.posCol = c.position() - pb.position();
    return m;
}

inline int posFor(const QTextDocument* doc, int line, int col, int lineShift,
                  int colShift)
{
    const int l = qBound(0, line + lineShift, qMax(0, doc->blockCount() - 1));
    const QTextBlock b = doc->findBlockByNumber(l);
    const int maxCol = qMax(0, int(b.text().size()));
    return b.position() + qBound(0, col + colShift, maxCol);
}

inline void apply(EditorWidget* ed, const Mark& m, int lineShift,
                  int colShift, bool collapse = false)
{
    QTextDocument* doc = ed->document();
    QTextCursor c(doc);
    const int a = posFor(doc, m.anchorLine, m.anchorCol, lineShift, colShift);
    const int p = posFor(doc, m.posLine, m.posCol, lineShift, colShift);
    c.setPosition(collapse ? p : a);
    c.setPosition(p, collapse ? QTextCursor::MoveAnchor
                              : QTextCursor::KeepAnchor);
    ed->setTextCursor(c);
    ed->ensureCursorVisible();
}

inline bool endsAtNextLineStart(const QTextCursor& cur, const QTextBlock& last)
{
    return cur.hasSelection()
        && cur.selectionEnd() == last.position()
        && cur.selectionStart() < last.position();
}
}  // namespace EditorLineHelp
