#include "EditorWidget.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QTextBlock>

namespace {
void uniqueLines(const QVector<MultiCaret>& all, QVector<int>* lines)
{
    int lastLine = -1;
    for (const MultiCaret& c : all) {
        if (c.line != lastLine) {
            lines->append(c.line);
            lastLine = c.line;
        }
    }
}
}  // namespace

void EditorWidget::applyMultiCopy()
{
    const QVector<MultiCaret> all = allCarets();
    QStringList texts;
    int lastLine = -1;
    for (const MultiCaret& c : all) {
        if (c.line == lastLine) {
            continue;
        }
        lastLine = c.line;
        const QTextBlock blk = document()->findBlockByNumber(c.line);
        if (blk.isValid()) {
            texts.append(blk.text());
        }
    }
    if (!texts.isEmpty()) {
        QGuiApplication::clipboard()->setText(texts.join(QLatin1Char('\n')));
    }
}

void EditorWidget::applyMultiCut()
{
    applyMultiCopy();
    const QVector<MultiCaret> all = allCarets();
    QVector<int> lines;
    uniqueLines(all, &lines);
    QVector<QPair<int, int>> ranges;
    QVector<int> newPositions;
    int removedBefore = 0;
    for (int line : lines) {
        const QTextBlock blk = document()->findBlockByNumber(line);
        if (!blk.isValid()) {
            continue;
        }
        const int start = blk.position();
        const int end = blk.next().isValid()
            ? blk.next().position()
            : start + blk.text().size();
        newPositions.append(start - removedBefore);
        removedBefore += end - start;
        ranges.append({ start, end });
    }
    if (ranges.isEmpty()) {
        return;
    }
    QTextCursor edit(document());
    edit.beginEditBlock();
    for (int i = ranges.size() - 1; i >= 0; --i) {
        edit.setPosition(ranges[i].first);
        edit.setPosition(ranges[i].second, QTextCursor::KeepAnchor);
        edit.removeSelectedText();
    }
    edit.endEditBlock();
    setAllCarets(caretsFromPositions(newPositions));
}

void EditorWidget::applyMultiPaste()
{
    QString clip = QGuiApplication::clipboard()->text();
    if (clip.isEmpty()) {
        return;
    }
    clip.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    QStringList lines = clip.split(QLatin1Char('\n'));
    if (lines.size() > 1 && lines.last().isEmpty()) {
        lines.removeLast();
    }
    const QVector<MultiCaret> all = allCarets();
    QStringList texts;
    if (all.size() > 1 && lines.size() == all.size()) {
        texts = lines;
    } else {
        const QString joined = lines.join(QLatin1Char('\n'));
        for (int i = 0; i < all.size(); ++i) {
            texts.append(joined);
        }
    }
    applyMultiTexts(all, texts);
}
