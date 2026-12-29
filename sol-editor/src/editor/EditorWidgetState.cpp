#include "EditorWidget.h"

#include <QTextBlock>
#include <QTextCursor>

#include "LineNumberArea.h"

void EditorWidget::setTokenHighlight(const QString& token)
{
    m_tempToken = token;
    rebuildOccurrenceCache();
    refreshDecorations();
    emit tokenHighlighted(token, m_occCache.value(token).size());
}

void EditorWidget::addBoxHighlight(const QString& token, BoxColor color)
{
    if (token.isEmpty()) {
        return;
    }
    bool replaced = false;
    for (auto& b : m_boxes) {
        if (b.first == token) {
            b.second = color;
            replaced = true;
            break;
        }
    }
    if (!replaced) {
        m_boxes.append({ token, color });
    }
    if (!replaced && m_index) {
        m_occCache.insert(token, m_index->occurrences(token));
    }
    refreshDecorations();
}

void EditorWidget::removeBoxHighlight(const QString& token)
{
    for (int i = 0; i < m_boxes.size(); ++i) {
        if (m_boxes[i].first == token) {
            m_boxes.removeAt(i);
            break;
        }
    }
    rebuildOccurrenceCache();
    refreshDecorations();
}

void EditorWidget::clearBoxHighlights()
{
    m_boxes.clear();
    rebuildOccurrenceCache();
    refreshDecorations();
}

bool EditorWidget::hasBoxHighlight(const QString& token) const
{
    for (const auto& b : m_boxes) {
        if (b.first == token) {
            return true;
        }
    }
    return false;
}

void EditorWidget::setSearchHits(const QVector<SearchHit>& hits, int current)
{
    m_searchHits = hits;
    m_currentHit = current;
    refreshDecorations();
}

void EditorWidget::clearSearchHits()
{
    m_searchHits.clear();
    m_currentHit = -1;
    refreshDecorations();
}

QString EditorWidget::tokenAtPosition(const QPoint& pos) const
{
    const QTextCursor c = cursorForPosition(pos);
    return TokenIndex::tokenAt(c.block().text(), c.positionInBlock());
}

void EditorWidget::goToLine(int line1)
{
    const int count = blockCount();
    if (count <= 0) {
        return;
    }
    clearMultiCursor();
    const int line0 = qBound(0, line1 - 1, count - 1);
    const QTextBlock blk = document()->findBlockByNumber(line0);
    if (!blk.isValid()) {
        return;
    }
    setTextCursor(QTextCursor(blk));
    centerCursor();
    setFocus();
}

void EditorWidget::selectRange(int block, int col, int len)
{
    const QTextBlock blk = document()->findBlockByNumber(block);
    if (!blk.isValid()) {
        return;
    }
    clearMultiCursor();
    const int textLen = blk.text().size();
    col = qBound(0, col, textLen);
    len = qBound(0, len, textLen - col);
    QTextCursor c(document());
    c.setPosition(blk.position() + col);
    c.setPosition(blk.position() + col + len, QTextCursor::KeepAnchor);
    setTextCursor(c);
    const QRect cr = cursorRect();
    if (!cr.intersects(viewport()->rect())) {
        centerCursor();
    }
}

void EditorWidget::onCursorPositionChanged()
{
    hideHover();
    if (m_gutter) {
        m_gutter->update();
    }
    refreshDecorations();
    emit cursorMoved(cursorLine() + 1, cursorColumn() + 1);
}
