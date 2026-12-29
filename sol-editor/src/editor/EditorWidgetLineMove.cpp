#include <QTextBlock>
#include <QTextCursor>

#include "EditorWidget.h"

void EditorWidget::moveCurrentLine(int delta)
{
    if (m_binary || delta == 0) {
        return;
    }
    clearMultiCursor();
    const QTextCursor cur = textCursor();
    const QTextBlock first = document()->findBlock(cur.selectionStart());
    const QTextBlock last = document()->findBlock(cur.selectionEnd());
    const int a = first.blockNumber();
    const int b = last.blockNumber();
    const int count = blockCount();
    if (count <= 1 || (delta < 0 && a == 0)
        || (delta > 0 && b == count - 1)) {
        return;
    }
    const int from = delta < 0 ? a - 1 : a;
    const int to = delta < 0 ? b : b + 1;
    const QTextBlock blkFrom = document()->findBlockByNumber(from);
    const QTextBlock blkTo = document()->findBlockByNumber(to);
    QStringList lines;
    for (QTextBlock blk = blkFrom; blk.isValid() && blk.blockNumber() <= to;
         blk = blk.next()) {
        lines << blk.text();
    }
    QStringList reordered = lines;
    if (delta < 0) {
        reordered.append(reordered.takeFirst());
    } else {
        reordered.prepend(reordered.takeLast());
    }
    const QString replacement = reordered.join(QLatin1Char('\n'));
    const int startPos = blkFrom.position();
    const int endPos = blkTo.position() + blkTo.length() - 1;
    const QTextBlock anchorBlk = document()->findBlock(cur.anchor());
    const QTextBlock posBlk = document()->findBlock(cur.position());
    const int anchorLine = anchorBlk.blockNumber();
    const int anchorCol = cur.anchor() - anchorBlk.position();
    const int posLine = posBlk.blockNumber();
    const int posCol = cur.position() - posBlk.position();
    QTextCursor edit(document());
    edit.beginEditBlock();
    edit.setPosition(startPos);
    edit.setPosition(endPos, QTextCursor::KeepAnchor);
    edit.insertText(replacement);
    edit.endEditBlock();
    auto newPos = [this, delta](int oldLine, int oldCol) {
        const int line = qBound(0, oldLine + delta, blockCount() - 1);
        const QTextBlock blk = document()->findBlockByNumber(line);
        const int maxCol = qMax(0, int(blk.text().size()));
        return blk.position() + qBound(0, oldCol, maxCol);
    };
    QTextCursor nc(document());
    nc.setPosition(newPos(anchorLine, anchorCol));
    nc.setPosition(newPos(posLine, posCol), QTextCursor::KeepAnchor);
    setTextCursor(nc);
    ensureCursorVisible();
    refreshDecorations();
}
