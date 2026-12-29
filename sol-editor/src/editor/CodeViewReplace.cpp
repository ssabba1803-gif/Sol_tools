#include "CodeView.h"

#include <QTimer>

#include "FindBar.h"
#include "core/SearchService.h"
#include "core/SearchUtil.h"

void CodeView::refreshSync()
{
    m_debounce->stop();
    m_search->cancel();
    ++m_reqId;
    bool truncated = false;
    const QVector<MatchPos> matches =
        runSearch(m_editor->toPlainText(), m_needle, m_case, nullptr,
                  &truncated);
    m_truncated = truncated;
    rebuildHits(matches);
    m_hasSearched = true;
}

void CodeView::onReplaceOne()
{
    const QString repl = m_find->replaceText();
    if (m_needle.isEmpty()) {
        return;
    }
    m_reselect = false;
    refreshSync();
    if (m_current < 0 || m_current >= m_hits.size()) {
        selectCurrent();
        return;
    }
    const int keepIndex = m_current;
    const SearchHit h = m_hits[m_current];
    m_internal = true;
    QTextCursor c = m_editor->textCursor();
    if (c.selectionStart() != h.pos || c.selectionEnd() != h.pos + h.len) {
        m_editor->selectRange(h.block, h.col, h.len);
        c = m_editor->textCursor();
    }
    c.insertText(repl);
    m_internal = false;
    refreshSync();
    m_current = m_hits.isEmpty()
        ? -1
        : qBound(0, keepIndex, int(m_hits.size()) - 1);
    selectCurrent();
}

void CodeView::onReplaceAll()
{
    if (m_needle.isEmpty()) {
        return;
    }
    m_debounce->stop();
    m_search->cancel();
    ++m_reqId;
    bool truncated = false;
    const QString before = m_editor->toPlainText();
    const QVector<MatchPos> matches =
        runSearch(before, m_needle, m_case, nullptr, &truncated);
    if (truncated) {
        m_find->showNotice(QStringLiteral(
            "일치 50,000개 초과 — 모두 바꾸지 않았어요. 범위를 좁혀 주세요."));
        return;
    }
    const int replaced = int(matches.size());
    if (replaced == 0) {
        m_find->setMatchInfo(0, 0, false);
        return;
    }
    m_internal = true;
    QTextCursor group(m_editor->document());
    group.beginEditBlock();
    for (int i = replaced - 1; i >= 0; --i) {
        QTextCursor c(m_editor->document());
        c.setPosition(matches[i].pos);
        c.setPosition(matches[i].pos + matches[i].len,
                      QTextCursor::KeepAnchor);
        c.insertText(m_find->replaceText());
    }
    group.endEditBlock();
    m_internal = false;
    m_reselect = false;
    rebuildHits(runSearch(m_editor->toPlainText(), m_needle, m_case));
    m_current = m_hits.isEmpty()
        ? -1
        : qBound(0, qMax(m_current, 0), int(m_hits.size()) - 1);
    selectCurrent();
    m_find->showMessage(QStringLiteral("%1개 바꿈").arg(replaced));
}
