#include "EditorWidget.h"

#include <QTimer>

#include "EditorExtras.h"
#include "LineNumberArea.h"
#include "core/TokenIndexService.h"

namespace {
constexpr int kBigLines = 20000;
constexpr qint64 kBigChars = 1536 * 1024;
}  // namespace

void EditorWidget::setDocumentInfo(const QString& path, DocKind kind)
{
    m_path = path;
    m_kind = kind;
    if (m_highlighter) {
        delete m_highlighter;
        m_highlighter = nullptr;
    }
    if (m_docReady && !m_largeMode && !m_binary) {
        m_highlighter = createHighlighter(kind, document());
    }
}

void EditorWidget::setLoadedText(const QString& text, bool crlf,
                                 TextEncoding encoding,
                                 const QVector<bool>& lineEndings)
{
    m_loading = true;
    m_crlf = crlf;
    m_encoding = encoding;
    m_lineEndings = lineEndings;
    m_binary = false;
    m_binaryMessage.clear();
    setReadOnly(false);
    if (m_gutter) {
        m_gutter->show();
    }
    const int lines = text.count(QLatin1Char('\n')) + 1;
    m_largeMode = lines > kBigLines || text.size() > kBigChars;
    if (m_largeMode && m_highlighter) {
        delete m_highlighter;
        m_highlighter = nullptr;
    }
    setPlainText(text);
    m_docReady = true;
    if (!m_largeMode && !m_highlighter) {
        m_highlighter = createHighlighter(m_kind, document());
    }
    document()->setModified(false);
    m_loading = false;
    clearMultiCursor();
    m_tempToken.clear();
    m_boxes.clear();
    m_searchHits.clear();
    m_currentHit = -1;
    m_occCache.clear();
    m_index.reset();
    if (m_extra) {
        m_extra->hoverCtx.invalidate();
    }
    hideHover();
    ++m_version;
    updateGutterWidth();
    refreshDecorations();
    emit indexReadyChanged(false);
    startIndexTask();
}

void EditorWidget::setBinaryNotice(const QString& message)
{
    m_loading = true;
    m_binary = true;
    m_binaryMessage = message;
    m_docReady = true;
    m_largeMode = false;
    if (m_highlighter) {
        delete m_highlighter;
        m_highlighter = nullptr;
    }
    clearMultiCursor();
    clear();
    document()->setModified(false);
    setReadOnly(true);
    m_loading = false;
    m_tempToken.clear();
    m_boxes.clear();
    m_searchHits.clear();
    m_occCache.clear();
    m_index.reset();
    hideHover();
    if (m_indexTimer) {
        m_indexTimer->stop();
    }
    if (m_indexService) {
        m_indexService->cancelAndWait();
    }
    if (m_gutter) {
        m_gutter->hide();
    }
    setViewportMargins(0, 0, 0, 0);
    refreshDecorations();
    viewport()->update();
}

void EditorWidget::onTextChanged()
{
    if (m_loading || m_binary) {
        return;
    }
    ++m_version;
    if (m_extra) {
        m_extra->hoverCtx.invalidate();
    }
    refreshDecorations();
    scheduleIndexRebuild();
}

void EditorWidget::scheduleIndexRebuild()
{
    const bool big = m_largeMode || document()->characterCount() > 400000;
    m_indexTimer->start(big ? 650 : 320);
}

void EditorWidget::startIndexTask()
{
    if (m_binary) {
        return;
    }
    m_indexService->start(toPlainText(), m_version);
}

void EditorWidget::onIndexBuilt(quint64 version,
                                std::shared_ptr<const TokenIndex> index)
{
    if (version != m_version) {
        scheduleIndexRebuild();
        return;
    }
    m_index = index;
    rebuildOccurrenceCache();
    refreshDecorations();
    emit indexReadyChanged(true);
    if (!m_tempToken.isEmpty()) {
        const int count = m_occCache.value(m_tempToken).size();
        emit tokenHighlighted(m_tempToken, count);
    }
}
