#include "EditorWidget.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QTextBlock>

namespace {
int leadingSpacesToRemove(const QString& t)
{
    if (t.startsWith(QLatin1Char('\t'))) {
        return 1;
    }
    int remove = 0;
    while (remove < 4 && remove < t.size()
           && t.at(remove) == QLatin1Char(' ')) {
        ++remove;
    }
    return remove;
}

void unindentLine(const QTextBlock& b)
{
    const int remove = leadingSpacesToRemove(b.text());
    if (remove <= 0) {
        return;
    }
    QTextCursor lc(b);
    lc.setPosition(b.position() + remove, QTextCursor::KeepAnchor);
    lc.removeSelectedText();
}
}  // namespace

void EditorWidget::copyCurrentLine()
{
    const QTextBlock blk = textCursor().block();
    QGuiApplication::clipboard()->setText(blk.text() + QLatin1Char('\n'));
}

void EditorWidget::cutCurrentLine()
{
    QTextCursor c = textCursor();
    const QTextBlock blk = c.block();
    QGuiApplication::clipboard()->setText(blk.text() + QLatin1Char('\n'));
    c.beginEditBlock();
    c.movePosition(QTextCursor::StartOfBlock);
    if (blk.next().isValid()) {
        c.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
    } else {
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    }
    c.removeSelectedText();
    c.endEditBlock();
    setTextCursor(c);
}

void EditorWidget::indentSelection(bool outdent)
{
    QTextCursor c = textCursor();
    const bool multi = c.hasSelection()
        && document()->findBlock(c.selectionStart()).blockNumber()
            != document()->findBlock(c.selectionEnd()).blockNumber();
    if (!multi && !outdent) {
        const int col = c.positionInBlock();
        const int spaces = 4 - (col % 4);
        c.insertText(QString(spaces, QLatin1Char(' ')));
        setTextCursor(c);
        return;
    }
    const QTextBlock firstB = document()->findBlock(c.selectionStart());
    QTextBlock lastB = document()->findBlock(c.selectionEnd());
    const bool endAtStart = c.hasSelection()
        && c.selectionEnd() == lastB.position() && lastB != firstB;
    if (endAtStart) {
        lastB = lastB.previous();
    }
    QTextCursor edit(document());
    edit.beginEditBlock();
    QTextBlock b = firstB;
    while (b.isValid()) {
        if (outdent) {
            unindentLine(b);
        } else {
            QTextCursor lc(b);
            lc.insertText(QStringLiteral("    "));
        }
        if (b == lastB) {
            break;
        }
        b = b.next();
    }
    edit.endEditBlock();
    setTextCursor(c);
}

void EditorWidget::insertNewlineWithIndent()
{
    QTextCursor c = textCursor();
    if (c.hasSelection()) {
        c.removeSelectedText();
    }
    const QTextBlock blk = c.block();
    const QString before = blk.text().left(c.positionInBlock());
    QString indent;
    for (const QChar ch : before) {
        if (ch != QLatin1Char(' ') && ch != QLatin1Char('\t')) {
            break;
        }
        indent.append(ch);
    }
    const QString trimmed = before.trimmed();
    const bool opensBlock = trimmed.endsWith(QLatin1String("begin"))
        || trimmed.endsWith(QLatin1Char('{'));
    if (opensBlock) {
        indent.append(QStringLiteral("    "));
    }
    const bool closesBlock = trimmed.startsWith(QLatin1String("end"));
    if (closesBlock && indent.endsWith(QStringLiteral("    "))) {
        indent.chop(4);
    }
    c.insertText(QStringLiteral("\n") + indent);
    setTextCursor(c);
}
