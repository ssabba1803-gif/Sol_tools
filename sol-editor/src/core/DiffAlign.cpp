#include <algorithm>

#include "DiffInternal.h"

namespace {
constexpr qint64 kMaxPairCells = 120000;
constexpr double kMinSimilarity = 0.34;
}  // namespace

DiffRow DiffInternal::makeRow(int left, int right, DiffKind kind)
{
    DiffRow row;
    row.left = left;
    row.right = right;
    row.kind = kind;
    return row;
}

void DiffInternal::emitPair(const QStringList& left, int li,
                            const QStringList& right, int ri,
                            bool ignoreWs, QVector<DiffRow>* rows)
{
    if (lineEqual(left.at(li), right.at(ri), ignoreWs)) {
        rows->append(makeRow(li, ri, DiffKind::Equal));
        return;
    }
    DiffRow row = makeRow(li, ri, DiffKind::Modified);
    wordSpans(left.at(li), right.at(ri), ignoreWs, &row.leftSpans,
              &row.rightSpans);
    rows->append(row);
}

void DiffInternal::alignGreedy(const QStringList& left, int l0, int l1,
                               const QStringList& right, int r0, int r1,
                               bool ignoreWs, QVector<DiffRow>* rows)
{
    const int n = l1 - l0;
    const int m = r1 - r0;
    const int k = qMin(n, m);
    for (int t = 0; t < k; ++t) {
        emitPair(left, l0 + t, right, r0 + t, ignoreWs, rows);
    }
    for (int t = k; t < n; ++t) {
        rows->append(makeRow(l0 + t, -1, DiffKind::Removed));
    }
    for (int t = k; t < m; ++t) {
        rows->append(makeRow(-1, r0 + t, DiffKind::Added));
    }
}

void DiffInternal::alignBlock(const QStringList& left, int l0, int l1,
                              const QStringList& right, int r0, int r1,
                              bool ignoreWs, QVector<DiffRow>* rows)
{
    const int n = l1 - l0;
    const int m = r1 - r0;
    if (n == 0) {
        for (int j = 0; j < m; ++j) {
            rows->append(makeRow(-1, r0 + j, DiffKind::Added));
        }
        return;
    }
    if (m == 0) {
        for (int i = 0; i < n; ++i) {
            rows->append(makeRow(l0 + i, -1, DiffKind::Removed));
        }
        return;
    }
    if (n == 1 && m == 1) {
        emitPair(left, l0, right, r0, ignoreWs, rows);
        return;
    }
    if (qint64(n) * m > kMaxPairCells) {
        alignGreedy(left, l0, l1, right, r0, r1, ignoreWs, rows);
        return;
    }
    const int w = m + 1;
    const float inf = 1e9f;
    QVector<float> cost((n + 1) * w, 0.0f);
    QVector<quint8> move((n + 1) * w, 0);
    for (int i = 1; i <= n; ++i) {
        cost[i * w] = float(i);
        move[i * w] = 1;
    }
    for (int j = 1; j <= m; ++j) {
        cost[j] = float(j);
        move[j] = 2;
    }
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= m; ++j) {
            float best = cost[(i - 1) * w + j] + 1.0f;
            quint8 mv = 1;
            const float ins = cost[i * w + j - 1] + 1.0f;
            if (ins < best) {
                best = ins;
                mv = 2;
            }
            const double sim =
                lineSimilarity(left.at(l0 + i - 1), right.at(r0 + j - 1));
            const float pc = sim >= kMinSimilarity
                ? cost[(i - 1) * w + j - 1] + float(1.0 - sim) : inf;
            if (pc < best) {
                best = pc;
                mv = 0;
            }
            cost[i * w + j] = best;
            move[i * w + j] = mv;
        }
    }
    QVector<DiffRow> rev;
    int i = n;
    int j = m;
    while (i > 0 || j > 0) {
        const quint8 mv = move[i * w + j];
        const bool takeRow = i > 0 && (j == 0 || mv == 1);
        if (takeRow) {
            rev.append(makeRow(l0 + i - 1, -1, DiffKind::Removed));
            --i;
            continue;
        }
        const bool takeCol = j > 0 && (i == 0 || mv == 2);
        if (takeCol) {
            rev.append(makeRow(-1, r0 + j - 1, DiffKind::Added));
            --j;
            continue;
        }
        const int li = l0 + i - 1;
        const int ri = r0 + j - 1;
        DiffRow row = makeRow(li, ri, DiffKind::Modified);
        wordSpans(left.at(li), right.at(ri), ignoreWs, &row.leftSpans,
                  &row.rightSpans);
        rev.append(row);
        --i;
        --j;
    }
    std::reverse(rev.begin(), rev.end());
    rows->append(rev);
}
