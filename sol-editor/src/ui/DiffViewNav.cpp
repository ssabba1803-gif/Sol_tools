#include <QFileInfo>
#include <QLabel>
#include <QScrollBar>
#include <QToolButton>

#include "DiffView.h"
#include "editor/EditorWidget.h"

namespace {
int nearestRow(const QVector<int>& map, int line)
{
    for (int l = line; l < map.size(); ++l) {
        if (map.at(l) >= 0) {
            return map.at(l);
        }
    }
    for (int l = line - 1; l >= 0; --l) {
        if (map.at(l) >= 0) {
            return map.at(l);
        }
    }
    return -1;
}

int sideLineAtRow(const DiffResult& r, int row, bool rightSide)
{
    const DiffRow& rowData = r.rows.at(row);
    return rightSide ? rowData.right : rowData.left;
}

int nearestSideLine(const DiffResult& r, int row, bool rightSide)
{
    for (int i = row; i < r.rows.size(); ++i) {
        const int v = sideLineAtRow(r, i, rightSide);
        if (v >= 0) {
            return v;
        }
    }
    for (int i = row - 1; i >= 0; --i) {
        const int v = sideLineAtRow(r, i, rightSide);
        if (v >= 0) {
            return v;
        }
    }
    return -1;
}

void centerPane(EditorWidget* pane, int line)
{
    if (!pane || line < 0) {
        return;
    }
    const int lineH = qMax(1, pane->fontMetrics().lineSpacing());
    const int visible = qMax(1, pane->viewport()->height() / lineH);
    const int target = qMax(0, line - visible / 3);
    pane->verticalScrollBar()->setValue(target);
}
}  // namespace

void DiffView::syncOtherPane(bool fromLeft, int topLine)
{
    if (m_syncing || m_result.rows.isEmpty()) {
        return;
    }
    const QVector<int>& map = fromLeft ? m_leftToRow : m_rightToRow;
    int row = map.value(topLine, -1);
    if (row < 0) {
        row = nearestRow(map, topLine);
    }
    if (row < 0) {
        return;
    }
    const int target = nearestSideLine(m_result, row, !fromLeft);
    if (target < 0) {
        return;
    }
    EditorWidget* dst = fromLeft ? m_right : m_left;
    m_syncing = true;
    dst->verticalScrollBar()->setValue(target);
    m_syncing = false;
}

void DiffView::gotoNextDiff(bool forward)
{
    const int n = m_result.blocks.size();
    if (n <= 0) {
        return;
    }
    if (m_blockIndex < 0) {
        m_blockIndex = forward ? 0 : n - 1;
    } else {
        m_blockIndex = (m_blockIndex + (forward ? 1 : -1) + n) % n;
    }
    jumpToBlock(m_blockIndex);
    updateHeader();
}

void DiffView::jumpToBlock(int idx)
{
    if (idx < 0 || idx >= m_result.blocks.size()) {
        return;
    }
    const int startRow = m_result.blocks.at(idx);
    int endRow = startRow;
    while (endRow + 1 < m_result.rows.size()
           && m_result.rows.at(endRow + 1).kind != DiffKind::Equal) {
        ++endRow;
    }
    int lLine = -1;
    int rightLine = -1;
    for (int i = startRow; i <= endRow; ++i) {
        const DiffRow& r = m_result.rows.at(i);
        lLine = lLine < 0 && r.left >= 0 ? r.left : lLine;
        rightLine = rightLine < 0 && r.right >= 0 ? r.right : rightLine;
    }
    const int lTarget = lLine >= 0 ? lLine
        : nearestSideLine(m_result, startRow, false);
    const int rTarget = rightLine >= 0 ? rightLine
        : nearestSideLine(m_result, startRow, true);
    m_syncing = true;
    centerPane(m_left, lTarget);
    centerPane(m_right, rTarget);
    m_syncing = false;
}
