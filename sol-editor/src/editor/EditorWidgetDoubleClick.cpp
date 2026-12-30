#include "EditorWidget.h"

#include <QMouseEvent>
#include <QTextBlock>

#include "core/TokenIndex.h"
#include "core/WhitespaceSelect.h"

namespace {
// Character index under the mouse: Qt's cursorForPosition returns the
// nearest caret boundary, so the caret rect of the previous character tells
// which side of the cell the click landed on.
int clickedColumn(EditorWidget* ed, const QTextCursor& at, int x)
{
    int col = at.positionInBlock();
    if (col <= 0) {
        return col;
    }
    const QRect rightRect = ed->cursorRect(at);
    QTextCursor prev = at;
    prev.setPosition(at.position() - 1);
    const QRect leftRect = ed->cursorRect(prev);
    const int mid = (leftRect.x() + rightRect.x()) / 2;
    if (x < mid) {
        --col;
    }
    return col;
}
}  // namespace

void EditorWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    hideHover();
    const QPoint pos = event->position().toPoint();
    const QTextCursor at = cursorForPosition(pos);
    const QTextBlock block = at.block();
    int wsStart = 0;
    int wsLen = 0;
    const int col = clickedColumn(this, at, pos.x());
    if (whitespaceRunAt(block.text(), col, &wsStart, &wsLen)) {
        QTextCursor sel(document());
        sel.setPosition(block.position() + wsStart);
        sel.setPosition(block.position() + wsStart + wsLen,
                        QTextCursor::KeepAnchor);
        setTextCursor(sel);
        setTokenHighlight(QString());
        event->accept();
        return;
    }
    const QString token =
        TokenIndex::tokenAt(block.text(), at.positionInBlock());
    QPlainTextEdit::mouseDoubleClickEvent(event);
    if (!token.isEmpty()) {
        setTokenHighlight(token);
    }
}
