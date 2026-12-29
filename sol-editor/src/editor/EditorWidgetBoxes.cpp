#include "EditorWidget.h"

#include <QPainter>
#include <QTextBlock>
#include <QTextLayout>
#include <algorithm>

#include "core/Theme.h"

void EditorWidget::paintBoxHighlights()
{
    if (m_boxes.isEmpty() || m_occCache.isEmpty()) {
        return;
    }
    int firstLine = 0;
    int lastLine = 0;
    if (!visibleLineRange(&firstLine, &lastLine)) {
        return;
    }
    QPainter p(viewport());
    p.setRenderHint(QPainter::Antialiasing, true);
    for (const auto& box : m_boxes) {
        const auto it = m_occCache.constFind(box.first);
        if (it == m_occCache.constEnd()) {
            continue;
        }
        const QVector<TokenOccurrence>& occs = it.value();
        auto pos = std::lower_bound(
            occs.cbegin(), occs.cend(), firstLine,
            [](const TokenOccurrence& o, int line) { return o.line < line; });
        const QColor c = boxColorValue(box.second);
        QColor fill = c;
        fill.setAlpha(42);
        p.setPen(QPen(c, 1.5));
        p.setBrush(fill);
        for (; pos != occs.cend() && pos->line <= lastLine; ++pos) {
            const QTextBlock blk = document()->findBlockByNumber(pos->line);
            if (!blk.isValid()) {
                continue;
            }
            if (blk.text().mid(pos->col, pos->len) != box.first) {
                continue;
            }
            QTextLayout* lay = blk.layout();
            if (!lay) {
                continue;
            }
            const QTextLine line = lay->lineForTextPosition(pos->col);
            if (!line.isValid()) {
                continue;
            }
            const QRectF br =
                blockBoundingGeometry(blk).translated(contentOffset());
            const int endCol = qMin(pos->col + pos->len, blk.text().size());
            const qreal x1 = line.cursorToX(pos->col);
            const qreal x2 = line.cursorToX(endCol);
            QRectF r(br.left() + x1, br.top() + line.y(), x2 - x1,
                     line.height());
            r.adjust(0.5, 1.0, -0.5, -1.0);
            p.drawRoundedRect(r, 3.0, 3.0);
        }
    }
}
