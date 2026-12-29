#include "EditorWidget.h"

#include <QTextBlock>

#include "core/RtlAlign.h"

bool EditorWidget::alignRtl()
{
    if (m_binary || blockCount() <= 0) {
        return false;
    }
    const QTextCursor cur = textCursor();
    int firstLine = 0;
    int lastLine = blockCount() - 1;
    if (cur.hasSelection()) {
        const QTextBlock firstB = document()->findBlock(cur.selectionStart());
        QTextBlock lastB = document()->findBlock(cur.selectionEnd());
        const bool endAtStart = lastB != firstB
            && cur.selectionEnd() == lastB.position();
        lastB = endAtStart ? lastB.previous() : lastB;
        firstLine = firstB.blockNumber();
        lastLine = lastB.blockNumber();
    }
    const QTextBlock first = document()->findBlockByNumber(firstLine);
    const QTextBlock last = document()->findBlockByNumber(lastLine);
    if (!first.isValid() || !last.isValid()) {
        return false;
    }
    QStringList lines;
    QTextBlock b = first;
    while (b.isValid()) {
        lines.append(b.text());
        if (b == last) {
            break;
        }
        b = b.next();
    }
    const QString original = lines.join(QLatin1Char('\n'));
    const QString aligned = alignRtlText(original);
    if (aligned == original) {
        return false;
    }
    clearMultiCursor();
    const int start = first.position();
    const int end = last.position() + last.text().size();
    QTextCursor edit(document());
    edit.beginEditBlock();
    edit.setPosition(start);
    edit.setPosition(end, QTextCursor::KeepAnchor);
    edit.insertText(aligned);
    edit.endEditBlock();
    const int maxPos = qMax(0, document()->characterCount() - 1);
    const int endPos = qMin(maxPos, start + aligned.size());
    QTextCursor after(document());
    after.setPosition(endPos);
    setTextCursor(after);
    refreshDecorations();
    return true;
}
