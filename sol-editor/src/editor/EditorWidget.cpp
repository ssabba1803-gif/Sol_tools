#include "EditorWidget.h"

#include <QFontMetricsF>
#include <QResizeEvent>
#include <QTimer>

#include "EditorExtras.h"
#include "LineNumberArea.h"
#include "core/Settings.h"
#include "core/Theme.h"
#include "core/TokenIndexService.h"

namespace {
constexpr int kRightPad = 132;  // room for the floating top-right capsule
}  // namespace

EditorWidget::EditorWidget(QWidget* parent) : QPlainTextEdit(parent)
{
    setupPalette();
    m_fontPx = Settings::fontSize();
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setWordWrapMode(QTextOption::NoWrap);
    setFrameShape(QFrame::NoFrame);
    setCursorWidth(2);
    document()->setDocumentMargin(4);
    m_gutter = new LineNumberArea(this);
    m_indexService = new TokenIndexService(this);
    m_indexTimer = new QTimer(this);
    m_indexTimer->setSingleShot(true);
    connect(m_indexTimer, &QTimer::timeout, this,
            &EditorWidget::startIndexTask);
    connect(m_indexService, &TokenIndexService::indexed, this,
            &EditorWidget::onIndexBuilt);
    connect(this, &QPlainTextEdit::blockCountChanged, this,
            &EditorWidget::updateGutterWidth);
    connect(this, &QPlainTextEdit::updateRequest, this,
            &EditorWidget::onUpdateRequest);
    connect(this, &QPlainTextEdit::textChanged, this,
            &EditorWidget::onTextChanged);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this,
            &EditorWidget::onCursorPositionChanged);
    applyFont();
    updateGutterWidth();
    initHoverExtras();
    refreshDecorations();
}

EditorWidget::~EditorWidget()
{
    delete m_extra;
    m_extra = nullptr;
    if (m_highlighter) {
        delete m_highlighter;
        m_highlighter = nullptr;
    }
}

void EditorWidget::setupPalette()
{
    QPalette p = palette();
    p.setColor(QPalette::Base, Theme::color(Theme::kBg));
    p.setColor(QPalette::Text, Theme::color(Theme::kText));
    p.setColor(QPalette::Highlight, Theme::color(Theme::kSelection));
    p.setColor(QPalette::HighlightedText, Qt::white);
    setPalette(p);
}

void EditorWidget::applyFont()
{
    QFont f = Theme::fixedFont();
    f.setPixelSize(m_fontPx);
    setFont(f);
    const qreal adv = QFontMetricsF(f).horizontalAdvance(QLatin1Char(' '));
    setTabStopDistance(adv * 4.0);
    if (m_gutter) {
        updateGutterWidth();
        m_gutter->update();
    }
}

void EditorWidget::setFontSize(int px)
{
    px = qBound(kMinFontPx, px, kMaxFontPx);
    if (px == m_fontPx) {
        return;
    }
    m_fontPx = px;
    Settings::setFontSize(px);
    applyFont();
    refreshDecorations();
    emit fontSizeChanged(px);
}

void EditorWidget::resetFontSize()
{
    setFontSize(kDefaultFontPx);
}

void EditorWidget::rehighlightNow()
{
    if (m_highlighter) {
        m_highlighter->rehighlight();
    }
}

void EditorWidget::resizeEvent(QResizeEvent* event)
{
    QPlainTextEdit::resizeEvent(event);
    const QRect cr = contentsRect();
    m_gutter->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(),
                                cr.height()));
}

int EditorWidget::lineNumberAreaWidth() const
{
    const int digits = QString::number(qMax(1, blockCount())).size();
    QFont f = font();
    f.setPixelSize(qMax(8, m_fontPx - 2));
    const QFontMetrics fm(f);
    const int textW = fm.horizontalAdvance(QLatin1Char('9')) * digits;
    return 2 + textW + 3;
}

void EditorWidget::updateGutterWidth()
{
    setViewportMargins(lineNumberAreaWidth(), 0, kRightPad, 0);
    if (!m_gutter) {
        return;
    }
    const QRect cr = contentsRect();
    m_gutter->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(),
                                cr.height()));
    m_gutter->update();
}
