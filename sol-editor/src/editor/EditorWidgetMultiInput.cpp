#include "EditorWidget.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QTextBlock>

void EditorWidget::mousePressEvent(QMouseEvent* event)
{
    hideHover();
    if (m_binary) {
        event->accept();
        return;
    }
    const bool middle = event->button() == Qt::MiddleButton;
    const bool altShift = event->button() == Qt::LeftButton
        && event->modifiers().testFlag(Qt::AltModifier)
        && event->modifiers().testFlag(Qt::ShiftModifier);
    if (middle || altShift) {
        const QTextCursor at = cursorForPosition(event->position().toPoint());
        m_colDragging = true;
        m_colAnchorLine = at.blockNumber();
        m_colAnchorCol = at.positionInBlock();
        QTextCursor c = at;
        c.clearSelection();
        setTextCursor(c);
        setFocus();
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && hasMultiCursor()) {
        clearMultiCursor();
    }
    QPlainTextEdit::mousePressEvent(event);
}

void EditorWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (m_colDragging) {
        const QTextCursor at = cursorForPosition(event->position().toPoint());
        selectColumnBlock(m_colAnchorLine, m_colAnchorCol, at.blockNumber());
        event->accept();
        return;
    }
    updateHoverFromMouse(event->position().toPoint());
    QPlainTextEdit::mouseMoveEvent(event);
}

void EditorWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_colDragging) {
        m_colDragging = false;
        event->accept();
        return;
    }
    QPlainTextEdit::mouseReleaseEvent(event);
}

bool EditorWidget::handleMultiKey(QKeyEvent* e)
{
    const Qt::KeyboardModifiers mods = e->modifiers();
    const int key = e->key();
    if (key == Qt::Key_Escape) {
        clearMultiCursor();
        return true;
    }
    if (mods.testFlag(Qt::ControlModifier)) {
        return handleMultiCtrl(e);
    }
    if (mods.testFlag(Qt::AltModifier)) {
        return false;
    }
    if (key == Qt::Key_Backspace) { applyMultiBackspace(false); return true; }
    if (key == Qt::Key_Delete) { applyMultiBackspace(true); return true; }
    if (key == Qt::Key_Return || key == Qt::Key_Enter) {
        applyMultiInsert(QStringLiteral("\n"));
        return true;
    }
    if (key == Qt::Key_Tab) {
        applyMultiInsert(QStringLiteral("    "));
        return true;
    }
    return handleMultiNav(e);
}

bool EditorWidget::handleMultiCtrl(QKeyEvent* e)
{
    if (e->modifiers().testFlag(Qt::ShiftModifier)) {
        return false;
    }
    const int key = e->key();
    if (key == Qt::Key_C) { applyMultiCopy(); return true; }
    if (key == Qt::Key_X) { applyMultiCut(); return true; }
    if (key == Qt::Key_V) { applyMultiPaste(); return true; }
    if (key == Qt::Key_A) {
        clearMultiCursor();
        selectAll();
        return true;
    }
    if (key == Qt::Key_Z || key == Qt::Key_Y) {
        clearMultiCursor();
        return false;
    }
    return false;
}

bool EditorWidget::handleMultiNav(QKeyEvent* e)
{
    const int key = e->key();
    if (key == Qt::Key_Left) { moveMultiCarets(0, -1); return true; }
    if (key == Qt::Key_Right) { moveMultiCarets(0, 1); return true; }
    if (key == Qt::Key_Up) { moveMultiCarets(-1, 0); return true; }
    if (key == Qt::Key_Down) { moveMultiCarets(1, 0); return true; }
    if (key == Qt::Key_Home || key == Qt::Key_End) {
        QVector<MultiCaret> all = allCarets();
        const bool toEnd = key == Qt::Key_End;
        for (MultiCaret& c : all) {
            const QTextBlock blk = document()->findBlockByNumber(c.line);
            c.col = toEnd && blk.isValid() ? blk.text().size() : 0;
        }
        setAllCarets(all);
        return true;
    }
    const QString t = e->text();
    if (!t.isEmpty() && t.at(0).isPrint()) {
        applyMultiInsert(t);
        return true;
    }
    clearMultiCursor();
    return false;
}
