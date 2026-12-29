#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

// v1.2 split diff engine: line-fixed (1:1) and smart alignment modes.
enum class DiffMode { LineFixed, Smart };

enum class DiffKind { Equal, Modified, Added, Removed };

struct DiffSpan {
    int start = 0;
    int len = 0;
};

struct DiffRow {
    int left = -1;
    int right = -1;
    DiffKind kind = DiffKind::Equal;
    QVector<DiffSpan> leftSpans;
    QVector<DiffSpan> rightSpans;
};

struct DiffResult {
    QVector<DiffRow> rows;
    QVector<int> blocks;
    int changedCount() const { return blocks.size(); }
};

// Splits text into display lines (CRLF/CR normalized; final newline dropped).
QStringList diffSplitLines(const QString& text);

// mode: LineFixed compares the same line numbers 1:1.
//       Smart uses Myers anchors + similarity line pairing + word spans.
// ignoreWs: ignore all whitespace differences when comparing lines.
DiffResult computeDiff(const QString& leftText, const QString& rightText,
                       DiffMode mode, bool ignoreWs);
