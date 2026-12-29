#pragma once

#include <QHash>
#include <QLabel>
#include <QPoint>
#include <QSet>
#include <QString>
#include <QTimer>
#include <memory>

#include "EditorOverlay.h"
#include "core/HoverInfo.h"

// v1.2 editor feature state: bookmarks, hover mini-tip, diff overlay.
struct EditorExtras {
    QSet<int> bookmarks;
    QTimer* hoverTimer = nullptr;
    QLabel* hoverTip = nullptr;
    QPoint hoverPos;
    HoverContext hoverCtx;
    std::shared_ptr<const QHash<QString, QString>> modules;
    int pendingLine = -1;
    int pendingCol = -1;
    int pendingX = 0;
    int pendingY = 0;
    QString lastTipPlain;
    OverlayPtr overlay;
};
