#pragma once

#include <QKeySequence>
#include <QString>
#include <QVector>

enum class Action {
    Save,
    Find,
    Replace,
    Goto,
    RtlAlign,
    CloseTab,
    NextTab,
    OpenFile,
    OpenFolder,
    ToggleTree,
    FindInFiles,
    ReplaceInFiles,
    ShowKeys,
    Definition,
    QuickOpen,
    Compare,
    NavBack,
    NavForward,
    AddCursorUp,
    AddCursorDown,
    MoveLineUp,
    MoveLineDown,
    ToggleComment,
    SelectNextOccurrence,
    DuplicateLineUp,
    DuplicateLineDown,
    DeleteLine,
    Count
};

struct ActionInfo {
    Action action;
    const char* id;
    const char* label;
    const char* defaultKey;
};

// Rebindable keyboard actions. Bindings persist through Settings
// (QSettings) and conflicts between actions are rejected.
const QVector<ActionInfo>& shortcutActions();
QString actionLabel(Action action);
QString actionId(Action action);
QKeySequence actionKey(Action action);
QString actionKeyText(Action action);
Action actionForSequence(const QKeySequence& seq);
bool assignActionKey(Action action, const QKeySequence& seq,
                     Action* conflict = nullptr);
void resetActionKeys();
void reloadActionKeys();
