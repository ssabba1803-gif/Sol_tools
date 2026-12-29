#pragma once

#include <QPoint>

class EditorWidget;

// Shows the editor context menu: standard edit actions, the six-color
// "색상 강조 고정" palette, and highlight release entries.
void showEditorMenu(EditorWidget* editor, const QPoint& pos,
                    const QPoint& globalPos);
