#pragma once

#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>

#include "core/SessionStore.h"

// Pending per-tab restore info applied when each file finishes loading.
struct SessionRestore {
    QHash<QString, SessionTab> tabs;
    QStringList order;
    QSet<QString> applied;
    QString activePath;
    bool activeActivated = false;
};
