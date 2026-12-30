#pragma once

#include <QString>

// Double-click on whitespace selects only the contiguous run of spaces and
// tabs containing index (VS Code / Notepad++ behaviour). Returns false when
// line[index] is not ' ' or '\t'.
bool whitespaceRunAt(const QString& line, int index, int* start, int* len);
