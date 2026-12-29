#include <QPainter>
#include <QTextBlock>

#include "EditorExtras.h"
#include "EditorWidget.h"
#include "LineNumberArea.h"

namespace {
void appendLineBg(QVector<QTextEdit::ExtraSelection>& list,
                  const QTextBlock& blk, const QColor& bg)
{
    if (!bg.isValid()) {
        return;
    }
    QTextEdit::ExtraSelection sel;
    sel.format.setBackground(bg);
    sel.format.setProperty(QTextFormat::FullWidthSelection, true);
    sel.cursor = QTextCursor(blk);
    sel.cursor.clearSelection();
    list.append(sel);
}

void appendSpans(QVector<QTextEdit::ExtraSelection>& list,
                 const QTextBlock& blk, const OverlayLine& ov)
{
    if (!ov.spanBg.isValid()) {
        return;
    }
    const int maxPos = qMax(0, blk.length() - 1);
    for (const OverlaySpan& sp : ov.spans) {
        if (sp.len <= 0 || sp.start < 0) {
            continue;
        }
        const int s = qMin(sp.start, maxPos);
        const int e = qMin(sp.start + sp.len, maxPos);
        QTextEdit::ExtraSelection sel;
        sel.format.setBackground(ov.spanBg);
        sel.cursor = QTextCursor(blk);
        sel.cursor.setPosition(blk.position() + s);
        sel.cursor.setPosition(blk.position() + e, QTextCursor::KeepAnchor);
        list.append(sel);
    }
}
}  // namespace

void EditorWidget::setOverlay(OverlayPtr overlay)
{
    if (!m_extra) {
        return;
    }
    m_extra->overlay = std::move(overlay);
    refreshDecorations();
    if (m_gutter) {
        m_gutter->update();
    }
}

const OverlayLine* EditorWidget::overlayFor(int line) const
{
    if (!m_extra || !m_extra->overlay) {
        return nullptr;
    }
    const auto it = m_extra->overlay->constFind(line);
    return it == m_extra->overlay->constEnd() ? nullptr : &it.value();
}

void EditorWidget::paintGutterMarks(QPainter& p, int blockNumber, int top,
                                    int h)
{
    const OverlayLine* ov = overlayFor(blockNumber);
    if (ov && ov->bar.isValid()) {
        p.fillRect(0, top, 3, h, ov->bar);
    }
    if (!isBookmarked(blockNumber)) {
        return;
    }
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(QStringLiteral("#A78BFA")));
    p.drawEllipse(QPoint(8, top + h / 2), 2, 2);
}

QColor EditorWidget::gutterNumberColor(int blockNumber,
                                       const QColor& normal) const
{
    const OverlayLine* ov = overlayFor(blockNumber);
    if (!ov || !ov->bar.isValid()) {
        return normal;
    }
    return ov->bar.lighter(170);
}

void EditorWidget::appendOverlaySelections(
    QVector<QTextEdit::ExtraSelection>& list, int firstLine,
    int lastLine) const
{
    if (!m_extra || !m_extra->overlay) {
        return;
    }
    const OverlayMap& map = *m_extra->overlay;
    for (auto it = map.cbegin(); it != map.cend(); ++it) {
        const int line = it.key();
        if (line < firstLine || line > lastLine) {
            continue;
        }
        const QTextBlock blk = document()->findBlockByNumber(line);
        if (!blk.isValid()) {
            continue;
        }
        const OverlayLine& ov = it.value();
        appendLineBg(list, blk, ov.bg);
        appendSpans(list, blk, ov);
    }
}
