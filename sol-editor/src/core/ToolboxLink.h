#pragma once

#include <QString>
#include <QVector>

struct ToolboxTool {
    const char* id;
    const char* label;
};

const QVector<ToolboxTool>& toolboxTools();
bool isVerilogPath(const QString& path);
QString resolveToolboxExecutable();
bool launchToolbox(const QString& toolId, const QString& filePath,
                   QString* error);
