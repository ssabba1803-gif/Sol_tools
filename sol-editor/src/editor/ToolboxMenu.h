#pragma once

#include <functional>

class QMenu;
class QWidget;
class QString;

// Adds verilog-toolbox popup tool entries for a Verilog file plus a path
// configuration entry to an existing context menu.
void addToolboxMenuItems(QMenu* menu, const QString& filePath,
                         QWidget* parent,
                         const std::function<void(const QString&)>& notify);
