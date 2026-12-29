#include <QKeyEvent>
#include <QTextBlock>

#include "EditorWidget.h"
#include "core/Shortcuts.h"

bool EditorWidget::handleActionKey(QKeyEvent* e)
{
    const QKeySequence seq(e->keyCombination());
    if (seq == actionKey(Action::Save)) {
        emit saveRequested();
        return true;
    }
    if (seq == actionKey(Action::Find)) {
        emit findRequested(false);
        return true;
    }
    if (seq == actionKey(Action::Replace)) {
        emit findRequested(true);
        return true;
    }
    if (seq == actionKey(Action::Goto)) {
        emit gotoRequested();
        return true;
    }
    if (seq == actionKey(Action::RtlAlign)) {
        alignRtl();
        return true;
    }
    if (seq == actionKey(Action::CloseTab)) {
        emit closeRequested();
        return true;
    }
    if (seq == actionKey(Action::AddCursorUp)) {
        addVerticalCursor(-1);
        return true;
    }
    if (seq == actionKey(Action::AddCursorDown)) {
        addVerticalCursor(1);
        return true;
    }
    if (seq == actionKey(Action::MoveLineUp)) {
        moveCurrentLine(-1);
        return true;
    }
    if (seq == actionKey(Action::MoveLineDown)) {
        moveCurrentLine(1);
        return true;
    }
    if (seq == actionKey(Action::ToggleComment)) {
        toggleComment();
        return true;
    }
    if (seq == actionKey(Action::SelectNextOccurrence)) {
        selectNextOccurrence();
        return true;
    }
    if (seq == actionKey(Action::DuplicateLineUp)) {
        duplicateLines(-1);
        return true;
    }
    if (seq == actionKey(Action::DuplicateLineDown)) {
        duplicateLines(1);
        return true;
    }
    if (seq == actionKey(Action::DeleteLine)) {
        deleteLines();
        return true;
    }
    if (seq == actionKey(Action::Definition)) {
        const QTextCursor c = textCursor();
        const QTextBlock blk = c.block();
        int st = 0;
        int len = 0;
        const QString tok =
            TokenIndex::tokenAt(blk.text(), c.positionInBlock(), &st, &len);
        emit definitionRequested(tok, blk.blockNumber(), st, len);
        return true;
    }
    return false;
}
