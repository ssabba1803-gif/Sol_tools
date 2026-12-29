#include <QTextBlock>
#include <algorithm>

#include "EditorExtras.h"
#include "EditorWidget.h"
#include "LineNumberArea.h"

void EditorWidget::toggleBookmark()
{
    if (m_binary || !m_extra) {
        return;
    }
    const int line = cursorLine();
    const bool had = m_extra->bookmarks.contains(line);
    if (had) {
        m_extra->bookmarks.remove(line);
    } else {
        m_extra->bookmarks.insert(line);
    }
    if (m_gutter) {
        m_gutter->update();
    }
}

bool EditorWidget::isBookmarked(int line) const
{
    return m_extra && m_extra->bookmarks.contains(line);
}

QVector<int> EditorWidget::bookmarks() const
{
    QVector<int> out;
    if (!m_extra) {
        return out;
    }
    const int n = blockCount();
    for (const int line : m_extra->bookmarks) {
        if (line >= 0 && line < n) {
            out.append(line);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

void EditorWidget::setBookmarks(const QVector<int>& lines)
{
    if (!m_extra) {
        return;
    }
    m_extra->bookmarks.clear();
    const int n = blockCount();
    for (const int line : lines) {
        if (line >= 0 && line < n) {
            m_extra->bookmarks.insert(line);
        }
    }
    if (m_gutter) {
        m_gutter->update();
    }
}

void EditorWidget::clearBookmarks()
{
    if (!m_extra) {
        return;
    }
    m_extra->bookmarks.clear();
    if (m_gutter) {
        m_gutter->update();
    }
}

namespace {
int prevBookmark(const QVector<int>& marks, int cur)
{
    for (int i = marks.size() - 1; i >= 0; --i) {
        if (marks.at(i) < cur) {
            return marks.at(i);
        }
    }
    return marks.last();
}
}  // namespace

void EditorWidget::gotoNextBookmark(bool forward)
{
    const QVector<int> marks = bookmarks();
    if (marks.isEmpty()) {
        return;
    }
    const int cur = cursorLine();
    int target = marks.first();
    if (!forward) {
        goToLine(prevBookmark(marks, cur) + 1);
        return;
    }
    for (const int line : marks) {
        if (line > cur) {
            target = line;
            break;
        }
    }
    goToLine(target + 1);
}
