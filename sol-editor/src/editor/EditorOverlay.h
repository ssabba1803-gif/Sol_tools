#pragma once

#include <QColor>
#include <QHash>
#include <QVector>
#include <memory>

// Diff-view line styling applied on top of the editor document.
struct OverlaySpan {
    int start = 0;
    int len = 0;
};

struct OverlayLine {
    QColor bg;       // full-width line background
    QColor bar;      // gutter marker bar color
    QColor spanBg;   // inline word-change background
    QVector<OverlaySpan> spans;
};

using OverlayMap = QHash<int, OverlayLine>;
using OverlayPtr = std::shared_ptr<const OverlayMap>;
