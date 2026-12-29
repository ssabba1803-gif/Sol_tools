#pragma once

#include <QMetaType>
#include <QString>
#include <QVector>

struct MatchPos {
    int pos = 0;
    int len = 0;
};

struct SearchOutcome {
    quint64 requestId = 0;
    QVector<MatchPos> matches;
    bool canceled = false;
    bool truncated = false;
};

inline constexpr int kMaxSearchMatches = 50000;

Q_DECLARE_METATYPE(SearchOutcome)
