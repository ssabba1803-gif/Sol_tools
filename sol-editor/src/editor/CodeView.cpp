#include "CodeView.h"

#include <QResizeEvent>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>

#include "FindBar.h"
#include "GotoBar.h"
#include "core/SearchService.h"

CodeView::CodeView(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("codeView"));
    m_editor = new EditorWidget(this);
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    lay->addWidget(m_editor);
    m_find = new FindBar(this);
    m_find->hide();
    m_goto = new GotoBar(this);
    m_goto->hide();
    m_search = new SearchService(this);
    m_debounce = new QTimer(this);
    m_debounce->setSingleShot(true);
    connect(m_debounce, &QTimer::timeout, this, &CodeView::doSearch);
    connect(m_search, &SearchService::found, this, &CodeView::onSearchFound);
    connect(m_find, &FindBar::queryChanged, this, &CodeView::onQueryChanged);
    connect(m_find, &FindBar::nextRequested, this, &CodeView::onNext);
    connect(m_find, &FindBar::prevRequested, this, &CodeView::onPrev);
    connect(m_find, &FindBar::replaceRequested, this,
            [this](const QString&) { onReplaceOne(); });
    connect(m_find, &FindBar::replaceAllRequested, this,
            [this](const QString&) { onReplaceAll(); });
    connect(m_find, &FindBar::closeRequested, this, &CodeView::onFindClosed);
    connect(m_find, &FindBar::modeChanged, this, &CodeView::layoutOverlays);
    connect(m_goto, &GotoBar::lineEntered, this, &CodeView::onGotoLine);
    connect(m_goto, &GotoBar::closed, this, [this] {
        m_goto->hide();
        m_editor->setFocus();
    });
    connect(m_editor, &EditorWidget::saveRequested, this,
            &CodeView::saveRequested);
    connect(m_editor, &EditorWidget::closeRequested, this,
            &CodeView::closeRequested);
    connect(m_editor, &EditorWidget::findRequested, this, &CodeView::openFind);
    connect(m_editor, &EditorWidget::gotoRequested, this, &CodeView::openGoto);
    connect(m_editor, &EditorWidget::findNextRequested, this,
            [this](bool back) {
                if (back) {
                    onPrev();
                } else {
                    onNext();
                }
            });
    connect(m_editor, &QPlainTextEdit::textChanged, this,
            &CodeView::onDocEdited);
    layoutOverlays();
}

CodeView::~CodeView()
{
    m_search->cancelAndWait();
}

void CodeView::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    layoutOverlays();
}

void CodeView::layoutOverlays()
{
    m_find->adjustSize();
    m_find->move(width() - m_find->width() - 18, 10);
    m_goto->adjustSize();
    m_goto->move((width() - m_goto->width()) / 2, 12);
}

void CodeView::openFind(bool withReplace)
{
    const QTextCursor c = m_editor->textCursor();
    QString seed;
    if (c.hasSelection()) {
        const QString sel = c.selectedText();
        const bool singleLine = !sel.contains(QChar::ParagraphSeparator);
        seed = (singleLine && sel.size() < 120) ? sel : QString();
    }
    m_goto->hide();
    if (!seed.isEmpty()) {
        m_find->setSearchText(seed);
    }
    m_find->popup(withReplace);
    layoutOverlays();
    onQueryChanged(m_find->searchText(), m_find->caseSensitive());
}

void CodeView::openGoto()
{
    m_find->hide();
    m_goto->popup(m_editor->cursorLine() + 1, m_editor->blockCount());
    layoutOverlays();
}

void CodeView::closeOverlays()
{
    m_find->hide();
    m_goto->hide();
    m_debounce->stop();
    m_search->cancel();
    m_hasSearched = false;
    m_hits.clear();
    m_current = -1;
    m_editor->clearSearchHits();
}

void CodeView::onGotoLine(int line)
{
    m_goto->hide();
    m_editor->goToLine(line);
}

void CodeView::onDocEdited()
{
    if (m_internal) {
        return;
    }
    if (!m_find->isVisible() || m_needle.isEmpty()) {
        return;
    }
    const bool big = m_editor->document()->characterCount() > 400000;
    m_debounce->start(big ? 140 : 50);
}
