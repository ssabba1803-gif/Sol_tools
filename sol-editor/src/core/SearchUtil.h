#pragma once

#include "CancelFlag.h"
#include "SearchTypes.h"

// Pure text search helper; runs on worker threads or inline for replace-all.
// Positions are character offsets into `text`.
QVector<MatchPos> runSearch(const QString& text, const QString& needle,
                            bool caseSensitive,
                            const CancelFlag& cancel = nullptr,
                            bool* truncated = nullptr);
