#include <QTextBlock>
#include <QTextCursor>

#include <QPlainTextEdit>

#include "EditorWidget.h"

namespace {
bool boundaryOk(QTextDocument* doc, int start, const QString& needle)
{
    const bool wordStart = TokenIndex::isTokenChar(needle.at(0));
    const bool wordEnd =
        TokenIndex::isTokenChar(needle.at(needle.size() - 1));
    const int end = start + needle.size();
    const bool checkPrev = wordStart && start > 0;
    const int prevPos = start - 1;
    const QTextBlock pb = checkPrev ? doc->findBlock(prevPos) : QTextBlock();
    const int pc = prevPos - pb.position();
    const bool prevBad = checkPrev && pc >= 0 && pc < pb.text().size()
        && TokenIndex::isTokenChar(pb.text().at(pc));
    if (prevBad) {
        return false;
    }
    const int maxPos = qMax(0, doc->characterCount() - 1);
    const bool checkNext = wordEnd && end < maxPos;
    const QTextBlock nb = checkNext ? doc->findBlock(end) : QTextBlock();
    const int nc = end - nb.position();
    const bool nextBad = checkNext && nc >= 0 && nc < nb.text().size()
        && TokenIndex::isTokenChar(nb.text().at(nc));
    return !nextBad;
}

bool findOccurrence(QTextDocument* doc, const QString& needle, int from,
                    int limit, int* start, int* len)
{
    int pos = qMax(0, from);
    while (pos < limit) {
        const QTextCursor found = doc->find(
            needle, pos, QTextDocument::FindCaseSensitively);
        if (found.isNull()) {
            return false;
        }
        const int s = found.selectionStart();
        if (s >= limit) {
            return false;
        }
        const bool ok = boundaryOk(doc, s, needle);
        if (ok) {
            *start = s;
            *len = needle.size();
            return true;
        }
        pos = s + 1;
    }
    return false;
}
}  // namespace

namespace {
void selectWordAtCursor(QTextDocument* doc, const QTextCursor& cur,
                        QPlainTextEdit* ed)
{
    const QTextBlock blk = cur.block();
    int st = 0;
    int len = 0;
    const QString w =
        TokenIndex::tokenAt(blk.text(), cur.positionInBlock(), &st, &len);
    if (w.isEmpty()) {
        return;
    }
    QTextCursor c(doc);
    c.setPosition(blk.position() + st);
    c.setPosition(blk.position() + st + len, QTextCursor::KeepAnchor);
    ed->setTextCursor(c);
}
}  // namespace

void EditorWidget::selectNextOccurrence()
{
    if (m_binary) {
        return;
    }
    const QTextCursor cur = textCursor();
    if (!cur.hasSelection()) {
        selectWordAtCursor(document(), cur, this);
        return;
    }
    const QString needle = cur.selectedText();
    const bool singleLine = !needle.isEmpty()
        && !needle.contains(QChar::ParagraphSeparator);
    if (!singleLine) {
        return;
    }
    const QVector<MultiCaret> all = allCarets();
    int lastEnd = cur.selectionStart() + needle.size();
    for (const MultiCaret& c : all) {
        const int end = caretPosition(c) + qMax(c.len, 0);
        if (end > lastEnd) {
            lastEnd = end;
        }
    }
    const int docLen = qMax(0, document()->characterCount() - 1);
    const int firstStart = all.isEmpty() ? 0 : caretPosition(all.first());
    int s = -1;
    int len = 0;
    bool found = findOccurrence(document(), needle, lastEnd, docLen, &s, &len);
    if (!found) {
        found = findOccurrence(document(), needle, 0, qMax(firstStart, 0),
                               &s, &len);
    }
    if (!found) {
        return;
    }
    const QTextBlock b = document()->findBlock(s);
    QVector<MultiCaret> next = all;
    next.append({ b.blockNumber(), s - b.position(), len });
    setAllCarets(next);
}
