#include "EditorWidget.h"

#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>

#include "EditorMenu.h"
#include "core/Shortcuts.h"

void EditorWidget::keyPressEvent(QKeyEvent* event)
{
    hideHover();
    if (m_binary) {
        handleShortcut(event);
        event->accept();
        return;
    }
    if (hasMultiCursor() && handleMultiKey(event)) {
        event->accept();
        return;
    }
    if (handleShortcut(event)) {
        event->accept();
        return;
    }
    QPlainTextEdit::keyPressEvent(event);
}

bool EditorWidget::handleShortcut(QKeyEvent* e)
{
    if (handleActionKey(e)) {
        return true;
    }
    const Qt::KeyboardModifiers mods = e->modifiers();
    if (mods.testFlag(Qt::AltModifier)) {
        return false;
    }
    if (!mods.testFlag(Qt::ControlModifier)) {
        return handlePlainKey(e);
    }
    if (e->key() == Qt::Key_F2 && mods.testFlag(Qt::ControlModifier)) {
        toggleBookmark();
        return true;
    }
    switch (e->key()) {
    case Qt::Key_0: resetFontSize(); return true;
    case Qt::Key_Equal:
    case Qt::Key_Plus: setFontSize(m_fontPx + 1); return true;
    case Qt::Key_Minus: setFontSize(m_fontPx - 1); return true;
    default: break;
    }
    if (e->key() == Qt::Key_X && !mods.testFlag(Qt::ShiftModifier)
        && !textCursor().hasSelection()) {
        cutCurrentLine();
        return true;
    }
    if (e->key() == Qt::Key_C && !mods.testFlag(Qt::ShiftModifier)
        && !textCursor().hasSelection()) {
        copyCurrentLine();
        return true;
    }
    return false;
}

bool EditorWidget::handlePlainKey(QKeyEvent* e)
{
    const bool shift = e->modifiers().testFlag(Qt::ShiftModifier);
    if (e->key() == Qt::Key_F2) {
        gotoNextBookmark(!shift);
        return true;
    }
    if (e->key() == Qt::Key_F3) {
        emit findNextRequested(shift);
        return true;
    }
    if (e->key() == Qt::Key_Tab) {
        indentSelection(shift);
        return true;
    }
    if (e->key() == Qt::Key_Backtab) {
        indentSelection(true);
        return true;
    }
    if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
        insertNewlineWithIndent();
        return true;
    }
    return false;
}

void EditorWidget::wheelEvent(QWheelEvent* event)
{
    hideHover();
    if (!event->modifiers().testFlag(Qt::ControlModifier)) {
        QPlainTextEdit::wheelEvent(event);
        return;
    }
    const int delta = event->angleDelta().y();
    if (delta != 0) {
        setFontSize(m_fontPx + (delta > 0 ? 1 : -1));
    }
    event->accept();
}

void EditorWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    hideHover();
    const QTextCursor at = cursorForPosition(event->position().toPoint());
    const QString token =
        TokenIndex::tokenAt(at.block().text(), at.positionInBlock());
    QPlainTextEdit::mouseDoubleClickEvent(event);
    if (!token.isEmpty()) {
        setTokenHighlight(token);
    }
}

void EditorWidget::contextMenuEvent(QContextMenuEvent* event)
{
    hideHover();
    showEditorMenu(this, event->pos(), event->globalPos());
}

void EditorWidget::leaveEvent(QEvent* event)
{
    hideHover();
    QPlainTextEdit::leaveEvent(event);
}
