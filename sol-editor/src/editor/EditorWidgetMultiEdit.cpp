#include "EditorWidget.h"

#include <QTextBlock>

namespace {
QString indentFor(const QString& line, int col)
{
    const QString before = line.left(qBound(0, col, int(line.size())));
    int n = 0;
    while (n < before.size()
           && (before.at(n) == QLatin1Char(' ')
               || before.at(n) == QLatin1Char('\t'))) {
        ++n;
    }
    QString indent = before.left(n);
    const QString trimmed = before.trimmed();
    if (trimmed.endsWith(QLatin1String("begin"))
        || trimmed.endsWith(QLatin1Char('{'))) {
        indent += QStringLiteral("    ");
    }
    return indent;
}
}  // namespace

void EditorWidget::applyMultiTexts(const QVector<MultiCaret>& carets,
                                   const QStringList& texts)
{
    if (carets.isEmpty() || carets.size() != texts.size()) {
        return;
    }
    QVector<int> positions;
    QVector<int> lens;
    positions.reserve(carets.size());
    lens.reserve(carets.size());
    for (const MultiCaret& c : carets) {
        positions.append(caretPosition(c));
        lens.append(qMax(0, c.len));
    }
    QVector<int> newPositions;
    newPositions.reserve(carets.size());
    QTextCursor edit(document());
    edit.beginEditBlock();
    int delta = 0;
    for (int i = 0; i < positions.size(); ++i) {
        const int at = positions[i] + delta;
        const int removeLen = lens[i];
        edit.setPosition(at);
        if (removeLen > 0) {
            edit.setPosition(at + removeLen, QTextCursor::KeepAnchor);
        }
        edit.insertText(texts[i]);
        newPositions.append(at + texts[i].size());
        delta += texts[i].size() - removeLen;
    }
    edit.endEditBlock();
    setAllCarets(caretsFromPositions(newPositions));
}

void EditorWidget::applyMultiInsert(const QString& text)
{
    const QVector<MultiCaret> all = allCarets();
    QStringList texts;
    texts.reserve(all.size());
    for (const MultiCaret& c : all) {
        QString ins = text;
        if (text == QLatin1String("\n")) {
            const QTextBlock blk = document()->findBlockByNumber(c.line);
            ins += blk.isValid() ? indentFor(blk.text(), c.col)
                                 : QString();
        }
        texts.append(ins);
    }
    applyMultiTexts(all, texts);
}

void EditorWidget::applyMultiBackspace(bool forward)
{
    const QVector<MultiCaret> all = allCarets();
    QVector<int> positions;
    QVector<int> selLens;
    positions.reserve(all.size());
    selLens.reserve(all.size());
    for (const MultiCaret& c : all) {
        positions.append(caretPosition(c));
        selLens.append(qMax(0, c.len));
    }
    const int maxPos = qMax(0, document()->characterCount() - 1);
    QVector<int> newPositions(positions.size());
    QTextCursor edit(document());
    edit.beginEditBlock();
    for (int i = positions.size() - 1; i >= 0; --i) {
        const int at = positions[i];
        const int sel = selLens[i];
        if (sel > 0) {
            edit.setPosition(at);
            edit.setPosition(at + sel, QTextCursor::KeepAnchor);
            edit.removeSelectedText();
            newPositions[i] = at;
            continue;
        }
        const int len = forward ? (at < maxPos ? 1 : 0)
                                : (at > 0 ? -1 : 0);
        if (len == 0) {
            newPositions[i] = at;
            continue;
        }
        const int start = len > 0 ? at : at - 1;
        edit.setPosition(start);
        edit.setPosition(start + 1, QTextCursor::KeepAnchor);
        edit.removeSelectedText();
        newPositions[i] = start;
    }
    edit.endEditBlock();
    setAllCarets(caretsFromPositions(newPositions));
}

void EditorWidget::moveMultiCarets(int dLine, int dCol)
{
    const QVector<MultiCaret> all = allCarets();
    QVector<MultiCaret> next;
    next.reserve(all.size());
    const int count = blockCount();
    for (const MultiCaret& c : all) {
        const int line = qBound(0, c.line + dLine, count - 1);
        const QTextBlock blk = document()->findBlockByNumber(line);
        const int col = dCol == 0 ? c.col : c.col + dCol;
        next.append({ line, qBound(0, col, int(blk.text().size())) });
    }
    setAllCarets(next);
}
