#include <QTextBlock>
#include <QTextCursor>

#include "EditorLineHelp.h"
#include "EditorWidget.h"

namespace {
bool isBlankLine(const QString& s)
{
    return s.trimmed().isEmpty();
}

int firstNonSpace(const QString& s)
{
    int i = 0;
    while (i < s.size() && (s.at(i) == QLatin1Char(' ')
                            || s.at(i) == QLatin1Char('\t'))) {
        ++i;
    }
    return i;
}

bool lineCommented(const QString& s)
{
    const int i = firstNonSpace(s);
    return i + 1 < s.size() && s.at(i) == QLatin1Char('/')
        && s.at(i + 1) == QLatin1Char('/');
}

void toggleLineAt(QTextDocument* doc, const QTextBlock& blk, bool uncomment)
{
    const QString t = blk.text();
    if (isBlankLine(t)) {
        return;
    }
    const int col = firstNonSpace(t);
    if (!uncomment) {
        QTextCursor c(doc);
        c.setPosition(blk.position() + col);
        c.insertText(QStringLiteral("//"));
        return;
    }
    if (!lineCommented(t)) {
        return;
    }
    QTextCursor c(doc);
    c.setPosition(blk.position() + col);
    c.setPosition(blk.position() + col + 2, QTextCursor::KeepAnchor);
    c.removeSelectedText();
}

void countLines(const QTextDocument* doc, int a, int b, int* nonBlank,
                int* commented)
{
    for (int line = a; line <= b; ++line) {
        const QString t = doc->findBlockByNumber(line).text();
        if (isBlankLine(t)) {
            continue;
        }
        ++(*nonBlank);
        if (lineCommented(t)) {
            ++(*commented);
        }
    }
}
}  // namespace

void EditorWidget::toggleComment()
{
    if (m_binary) {
        return;
    }
    clearMultiCursor();
    const QTextCursor cur = textCursor();
    const QTextBlock first = document()->findBlock(cur.selectionStart());
    const QTextBlock last = document()->findBlock(cur.selectionEnd());
    const int a = first.blockNumber();
    int b = last.blockNumber();
    if (EditorLineHelp::endsAtNextLineStart(cur, last)) {
        --b;
    }
    int nonBlank = 0;
    int commented = 0;
    countLines(document(), a, b, &nonBlank, &commented);
    if (nonBlank == 0) {
        return;
    }
    const bool uncomment = commented == nonBlank;
    const EditorLineHelp::Mark mark =
        EditorLineHelp::capture(document(), cur);
    QTextCursor edit(document());
    edit.beginEditBlock();
    for (int line = b; line >= a; --line) {
        const QTextBlock blk = document()->findBlockByNumber(line);
        toggleLineAt(document(), blk, uncomment);
    }
    edit.endEditBlock();
    const int shift = uncomment ? -2 : 2;
    EditorLineHelp::apply(this, mark, 0, shift);
    refreshDecorations();
}
