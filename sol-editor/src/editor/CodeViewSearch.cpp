#include "CodeView.h"

#include <QTextBlock>
#include <QTimer>

#include "FindBar.h"
#include "core/SearchService.h"
#include "core/SearchUtil.h"

SearchHit CodeView::toHit(const MatchPos& m) const
{
    SearchHit h;
    const QTextBlock blk = m_editor->document()->findBlock(m.pos);
    h.block = blk.isValid() ? blk.blockNumber() : 0;
    h.col = m.pos - blk.position();
    h.len = m.len;
    h.pos = m.pos;
    return h;
}

void CodeView::onQueryChanged(const QString& text, bool caseSensitive)
{
    const bool changed = text != m_needle || caseSensitive != m_case;
    m_needle = text;
    m_case = caseSensitive;
    if (changed) {
        m_reselect = true;
        m_hasSearched = false;
    }
    if (text.isEmpty()) {
        m_debounce->stop();
        m_search->cancel();
        m_hits.clear();
        m_current = -1;
        m_editor->clearSearchHits();
        m_find->setMatchInfo(0, 0, false);
        return;
    }
    const bool big = m_editor->document()->characterCount() > 400000;
    m_debounce->start(big ? 140 : 50);
}

void CodeView::doSearch()
{
    ++m_reqId;
    m_search->search(m_editor->toPlainText(), m_needle, m_case, m_reqId);
}

void CodeView::onSearchFound(const SearchOutcome& outcome)
{
    if (outcome.requestId != m_reqId) {
        return;
    }
    m_truncated = outcome.truncated;
    rebuildHits(outcome.matches);
    m_hasSearched = true;
    selectCurrent();
}

void CodeView::rebuildHits(const QVector<MatchPos>& matches)
{
    m_hits.clear();
    m_hits.reserve(matches.size());
    for (const MatchPos& m : matches) {
        m_hits.append(toHit(m));
    }
    if (m_hits.isEmpty()) {
        m_current = -1;
        return;
    }
    if (!m_reselect && m_current >= 0) {
        m_current = qMin(m_current, int(m_hits.size()) - 1);
        return;
    }
    const int anchor = m_editor->textCursor().selectionStart();
    m_current = 0;
    for (int i = 0; i < m_hits.size(); ++i) {
        if (m_hits[i].pos >= anchor) {
            m_current = i;
            break;
        }
    }
    m_reselect = false;
}

void CodeView::selectCurrent()
{
    if (m_hits.isEmpty() || m_current < 0 || m_current >= m_hits.size()) {
        m_editor->setSearchHits(m_hits, -1);
        m_find->setMatchInfo(0, int(m_hits.size()), m_truncated);
        return;
    }
    m_editor->setSearchHits(m_hits, m_current);
    const SearchHit& h = m_hits[m_current];
    m_editor->selectRange(h.block, h.col, h.len);
    m_find->setMatchInfo(m_current, int(m_hits.size()), m_truncated);
}

void CodeView::onNext()
{
    if (m_hits.isEmpty() && m_needle.isEmpty()) {
        return;
    }
    if (m_hits.isEmpty()) {
        m_reselect = true;
        refreshSync();
        selectCurrent();
        return;
    }
    m_current = (m_current + 1) % m_hits.size();
    selectCurrent();
}

void CodeView::onPrev()
{
    if (m_hits.isEmpty() && m_needle.isEmpty()) {
        return;
    }
    if (m_hits.isEmpty()) {
        m_reselect = true;
        refreshSync();
        m_current = int(m_hits.size()) - 1;
        selectCurrent();
        return;
    }
    m_current = (m_current - 1 + m_hits.size()) % m_hits.size();
    selectCurrent();
}

void CodeView::onFindClosed()
{
    m_find->hide();
    m_debounce->stop();
    m_search->cancel();
    m_hasSearched = false;
    m_hits.clear();
    m_current = -1;
    m_editor->clearSearchHits();
    m_editor->setFocus();
}
