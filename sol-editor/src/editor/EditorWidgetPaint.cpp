#include "EditorWidget.h"

#include <QPainter>
#include <QTextBlock>
#include <QTextLayout>
#include <QTimer>

#include "LineNumberArea.h"
#include "core/Theme.h"

void EditorWidget::onUpdateRequest(const QRect& rect, int dy)
{
    if (m_inRefresh) {
        return;
    }
    if (dy != 0) {
        m_gutterDirty = QRect();
        m_gutter->scroll(0, dy);
        refreshDecorations();
        return;
    }
    const QRect band(0, rect.y(), m_gutter->width(), rect.height());
    m_gutterDirty = m_gutterDirty.united(band);
    if (rect.contains(viewport()->rect())) {
        m_pendingFullRefresh = true;
    }
    if (!m_gutterFlushScheduled) {
        m_gutterFlushScheduled = true;
        QTimer::singleShot(0, this, [this] { flushGutterUpdate(); });
    }
}

void EditorWidget::flushGutterUpdate()
{
    m_gutterFlushScheduled = false;
    if (!m_gutterDirty.isEmpty()) {
        const QRect dirty = m_gutterDirty;
        m_gutterDirty = QRect();
        m_gutter->update(dirty);
    }
    if (m_pendingFullRefresh) {
        m_pendingFullRefresh = false;
        updateGutterWidth();
        refreshDecorations();
    }
}

void EditorWidget::refreshDecorations()
{
    if (m_inRefresh) {
        return;
    }
    m_inRefresh = true;
    setExtraSelections(buildSelections());
    m_inRefresh = false;
}

void EditorWidget::paintEvent(QPaintEvent* event)
{
    if (m_binary) {
        QPainter p(viewport());
        p.fillRect(viewport()->rect(), Theme::color(Theme::kBg));
        QFont f = font();
        f.setPixelSize(13);
        p.setFont(f);
        p.setPen(Theme::color(Theme::kTextDim));
        const QRect area = viewport()->rect().adjusted(24, 24, -24, -24);
        p.drawText(area, Qt::AlignCenter | Qt::TextWordWrap,
                   m_binaryMessage);
        return;
    }
    QPlainTextEdit::paintEvent(event);
    paintBoxHighlights();
    paintMultiCursors();
}

void EditorWidget::paintMultiCursors()
{
    if (m_multi.isEmpty()) {
        return;
    }
    QPainter p(viewport());
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::color(Theme::kAccentLight));
    for (const MultiCaret& mc : m_multi) {
        const QTextBlock blk = document()->findBlockByNumber(mc.line);
        if (!blk.isValid() || !blk.isVisible()) {
            continue;
        }
        QTextLayout* lay = blk.layout();
        if (!lay) {
            continue;
        }
        const int maxCol = int(blk.text().size());
        const int col = qBound(0, mc.col, maxCol);
        const int selLen = qBound(0, mc.len, maxCol - col);
        const QTextLine tl = lay->lineForTextPosition(col);
        if (!tl.isValid()) {
            continue;
        }
        const QRectF br =
            blockBoundingGeometry(blk).translated(contentOffset());
        const qreal x = br.left() + tl.cursorToX(col);
        const qreal y = br.top() + tl.y();
        if (selLen > 0) {
            const QTextLine te = lay->lineForTextPosition(col + selLen);
            const qreal x2 = br.left() + te.cursorToX(col + selLen);
            p.fillRect(QRectF(x, y, qMax(2.0, x2 - x), tl.height()),
                       Theme::color(Theme::kSelection));
            continue;
        }
        p.drawRect(QRectF(x, y + 1.0, 2.0,
                          qMax(2.0, tl.height() - 1.0)));
    }
}

void EditorWidget::paintLineNumbers(QPaintEvent* event)
{
    QPainter p(m_gutter);
    p.fillRect(event->rect(), Theme::color(Theme::kPanelAlt));
    QFont f = font();
    f.setPixelSize(qMax(8, m_fontPx - 2));
    p.setFont(f);
    const int areaW = m_gutter->width();
    const int curLine = textCursor().blockNumber();
    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(
        blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    const QColor normal = Theme::color(Theme::kLineNumber);
    const QColor active(QStringLiteral("#7C7F8E"));
    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const int h = qRound(blockBoundingRect(block).height());
            paintGutterMarks(p, blockNumber, top, h);
            const QColor base = blockNumber == curLine ? active : normal;
            p.setPen(gutterNumberColor(blockNumber, base));
            p.drawText(0, top, areaW - 3, h,
                       Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(blockNumber + 1));
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}
