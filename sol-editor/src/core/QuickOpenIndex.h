#pragma once

#include <QString>
#include <QVector>

#include "CancelFlag.h"

// v1.2 Ctrl+P fuzzy quick-open index (fast recursive folder walk).
struct QuickFile {
    QString rel;   // relative path with '/' separators (displayed)
    QString abs;
    bool binary = false;
};

struct QuickMatch {
    int fileIndex = -1;
    int score = 0;
    QVector<int> positions;  // matched char offsets in rel (highlight hint)
};

inline constexpr int kMaxQuickFiles = 20000;

QVector<QuickFile> scanQuickFiles(const QString& root,
                                  const CancelFlag& cancel);
QVector<QuickMatch> quickFilter(const QVector<QuickFile>& files,
                                const QString& query, int limit = 100);
QString quickBaseName(const QString& rel);
