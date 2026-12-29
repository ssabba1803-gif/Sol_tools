#include <QTextBlock>
#include <algorithm>

#include "EditorWidget.h"

void EditorWidget::addVerticalCursor(int delta)
{
    if (m_binary) {
        return;
    }
    const int count = blockCount();
    if (count <= 1) {
        return;
    }
    const QVector<MultiCaret> all = allCarets();
    const int minLine = all.first().line;
    const int maxLine = all.last().line;
    const int target = delta > 0 ? maxLine + 1 : minLine - 1;
    const bool inRange = target >= 0 && target < count;
    if (!inRange) {
        return;
    }
    const bool exists = std::any_of(
        all.cbegin(), all.cend(),
        [target](const MultiCaret& c) { return c.line == target; });
    if (exists) {
        return;
    }
    const QTextBlock blk = document()->findBlockByNumber(target);
    const int col = qBound(0, textCursor().positionInBlock(),
                           int(blk.text().size()));
    QVector<MultiCaret> next = all;
    next.append({ target, col });
    setAllCarets(next);
}
