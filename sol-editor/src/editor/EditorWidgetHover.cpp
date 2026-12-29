#include <QTextBlock>
#include <QTextCursor>

#include "EditorExtras.h"
#include "EditorWidget.h"
#include "core/HoverInfo.h"

namespace {
QString tipHtml(const HoverTip& tip)
{
    QString html = QStringLiteral(
        "<div style='font-family:monospace; font-size:11px'>");
    html += QStringLiteral("<b style='color:#FFFFFF'>%1</b>")
                .arg(tip.title.toHtmlEscaped());
    for (const QString& l : tip.lines) {
        html += QStringLiteral("<br><span style='color:#A78BFA'>%1</span>")
                    .arg(l.toHtmlEscaped());
    }
    html += QStringLiteral("</div>");
    return html;
}
}  // namespace

void EditorWidget::initHoverExtras()
{
    m_extra = new EditorExtras();
    m_extra->hoverTimer = new QTimer(this);
    m_extra->hoverTimer->setSingleShot(true);
    connect(m_extra->hoverTimer, &QTimer::timeout, this,
            &EditorWidget::onHoverTick);
    m_extra->hoverTip = new QLabel(this);
    m_extra->hoverTip->setObjectName(QStringLiteral("hoverTip"));
    m_extra->hoverTip->setTextFormat(Qt::RichText);
    m_extra->hoverTip->setMargin(2);
    m_extra->hoverTip->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_extra->hoverTip->hide();
}

void EditorWidget::setModuleSources(
    std::shared_ptr<const QHash<QString, QString>> m)
{
    if (!m_extra) {
        return;
    }
    m_extra->modules = std::move(m);
    m_extra->hoverCtx.modulesShared = m_extra->modules;
}

void EditorWidget::updateHoverFromMouse(const QPoint& pos)
{
    if (!m_extra || m_binary || m_colDragging) {
        return;
    }
    if (pos == m_extra->hoverPos) {
        return;
    }
    m_extra->hoverPos = pos;
    const QTextCursor c = cursorForPosition(pos);
    const int line = c.blockNumber();
    const int col = c.positionInBlock();
    const bool same = line == m_extra->pendingLine
        && col == m_extra->pendingCol && m_extra->hoverTimer->isActive();
    if (same) {
        return;
    }
    m_extra->pendingLine = line;
    m_extra->pendingCol = col;
    hideHover();
    m_extra->hoverTimer->start(320);
}

void EditorWidget::onHoverTick()
{
    if (!m_extra) {
        return;
    }
    showHoverAt(m_extra->pendingLine, m_extra->pendingCol);
}

void EditorWidget::showHoverAt(int line, int col)
{
    if (!m_extra || m_binary || line < 0) {
        return;
    }
    const HoverTip tip = hoverAt(toPlainText(), line, col,
                                 &m_extra->hoverCtx);
    if (!tip.valid) {
        hideHover();
        return;
    }
    m_extra->lastTipPlain = tip.plainText();
    m_extra->hoverTip->setText(tipHtml(tip));
    m_extra->hoverTip->adjustSize();
    const QTextBlock blk = document()->findBlockByNumber(line);
    int x = 12;
    int y = 12;
    if (blk.isValid()) {
        QTextCursor c(blk);
        const int maxCol = qMax(0, blk.length() - 1);
        c.setPosition(blk.position() + qBound(0, col, maxCol));
        const QRect cr = cursorRect(c);
        const QPoint vp = viewport()->mapTo(this, cr.bottomLeft());
        x = vp.x() - 8;
        y = vp.y() + 6;
    }
    const QSize area = viewport()->size();
    const QSize tipSize = m_extra->hoverTip->size();
    const int maxX = qMax(4, area.width() - tipSize.width() - 10);
    const int maxY = qMax(4, area.height() - tipSize.height() - 10);
    x = qBound(10, x, maxX);
    y = qBound(10, y, maxY);
    m_extra->hoverTip->move(x, y);
    m_extra->hoverTip->show();
    m_extra->hoverTip->raise();
}

void EditorWidget::hideHover()
{
    if (!m_extra) {
        return;
    }
    if (m_extra->hoverTimer) {
        m_extra->hoverTimer->stop();
    }
    if (m_extra->hoverTip) {
        m_extra->hoverTip->hide();
    }
}

bool EditorWidget::hoverVisible() const
{
    return m_extra && m_extra->hoverTip && m_extra->hoverTip->isVisible();
}

QString EditorWidget::hoverText() const
{
    return m_extra ? m_extra->lastTipPlain : QString();
}
