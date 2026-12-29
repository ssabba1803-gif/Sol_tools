#include "EditorWidget.h"

#include <QTextBlock>
#include <algorithm>

#include "core/Theme.h"

namespace {
}  // namespace

bool EditorWidget::visibleLineRange(int* firstLine, int* lastLine) const
{
    const QTextBlock first = firstVisibleBlock();
    if (!first.isValid()) {
        return false;
    }
    *firstLine = first.blockNumber();
    *lastLine = *firstLine;
    QTextBlock b = first;
    while (b.isValid() && b.isVisible()) {
        *lastLine = b.blockNumber();
        const QRectF r =
            blockBoundingGeometry(b).translated(contentOffset());
        if (r.top() > viewport()->height()) {
            break;
        }
        b = b.next();
    }
    return true;
}

QVector<QTextEdit::ExtraSelection> EditorWidget::buildSelections() const
{
    QVector<QTextEdit::ExtraSelection> list;
    int firstLine = 0;
    int lastLine = 0;
    if (!visibleLineRange(&firstLine, &lastLine)) {
        return list;
    }
    auto addLine = [this, &list](int line, const QColor& bg) {
        const QTextBlock blk = document()->findBlockByNumber(line);
        if (!blk.isValid()) {
            return;
        }
        QTextEdit::ExtraSelection sel;
        sel.format.setBackground(bg);
        sel.format.setProperty(QTextFormat::FullWidthSelection, true);
        sel.cursor = QTextCursor(blk);
        sel.cursor.clearSelection();
        list.append(sel);
    };
    auto addRange = [&list](const QTextBlock& blk, int col, int len,
                            const QColor& bg, bool bold) {
        QTextEdit::ExtraSelection sel;
        sel.format.setBackground(bg);
        if (bold) {
            sel.format.setForeground(Qt::white);
        }
        sel.cursor = QTextCursor(blk);
        sel.cursor.setPosition(blk.position() + col);
        sel.cursor.setPosition(blk.position() + col + len,
                               QTextCursor::KeepAnchor);
        list.append(sel);
    };
    const QColor zebra = Theme::color(Theme::kZebra);
    for (int line = firstLine; line <= lastLine; ++line) {
        if ((line % 2) == 1) {
            addLine(line, zebra);
        }
    }
    addLine(textCursor().blockNumber(), Theme::color(Theme::kCurrentLine));
    appendOverlaySelections(list, firstLine, lastLine);

    auto hitIt = std::lower_bound(
        m_searchHits.cbegin(), m_searchHits.cend(), firstLine,
        [](const SearchHit& h, int line) { return h.block < line; });
    for (int i = int(hitIt - m_searchHits.cbegin());
         i < m_searchHits.size() && m_searchHits[i].block <= lastLine; ++i) {
        const SearchHit& h = m_searchHits[i];
        const QTextBlock blk = document()->findBlockByNumber(h.block);
        if (!blk.isValid()) {
            continue;
        }
        const bool cur = i == m_currentHit;
        addRange(blk, h.col, h.len,
                 cur ? QColor(QStringLiteral("#9E6A03"))
                     : QColor(QStringLiteral("#515C6A")),
                 cur);
    }
    const auto tokIt = m_occCache.constFind(m_tempToken);
    if (tokIt == m_occCache.constEnd()) {
        return list;
    }
    const QVector<TokenOccurrence>& occs = tokIt.value();
    auto pos = std::lower_bound(
        occs.cbegin(), occs.cend(), firstLine,
        [](const TokenOccurrence& o, int line) { return o.line < line; });
    for (; pos != occs.cend() && pos->line <= lastLine; ++pos) {
        const QTextBlock blk = document()->findBlockByNumber(pos->line);
        if (!blk.isValid()) {
            continue;
        }
        if (blk.text().mid(pos->col, pos->len) != m_tempToken) {
            continue;
        }
        addRange(blk, pos->col, pos->len, QColor(139, 92, 246, 90), false);
    }
    return list;
}

void EditorWidget::rebuildOccurrenceCache()
{
    m_occCache.clear();
    if (!m_index) {
        return;
    }
    if (!m_tempToken.isEmpty()) {
        m_occCache.insert(m_tempToken, m_index->occurrences(m_tempToken));
    }
    for (const auto& box : m_boxes) {
        if (!m_occCache.contains(box.first)) {
            m_occCache.insert(box.first, m_index->occurrences(box.first));
        }
    }
}

QVector<TokenOccurrence> EditorWidget::occurrences(const QString& token) const
{
    if (token.isEmpty() || !m_index) {
        return {};
    }
    return m_index->occurrences(token);
}
