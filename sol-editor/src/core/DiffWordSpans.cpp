#include <QtGlobal>
#include "DiffInternal.h"

namespace {
constexpr int kMaxWordCells = 40000;

QVector<int> lcsMatched(const QVector<DiffInternal::TokenSpan>& a,
                        const QVector<DiffInternal::TokenSpan>& b,
                        bool rightSide)
{
    const int n = a.size();
    const int m = b.size();
    QVector<int> flags(rightSide ? m : n, 0);
    if (n == 0 || m == 0) {
        return flags;
    }
    const int cols = m + 1;
    QVector<quint16> dp((n + 1) * cols, 0);
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= m; ++j) {
            const bool same = a.at(i - 1).text == b.at(j - 1).text;
            const quint16 diag = dp[(i - 1) * cols + j - 1];
            const quint16 up = dp[(i - 1) * cols + j];
            const quint16 lf = dp[i * cols + j - 1];
            dp[i * cols + j] = same ? quint16(diag + 1)
                : (up >= lf ? up : lf);
        }
    }
    int i = n;
    int j = m;
    while (i > 0 && j > 0) {
        if (a.at(i - 1).text == b.at(j - 1).text) {
            flags[rightSide ? (j - 1) : (i - 1)] = 1;
            --i;
            --j;
            continue;
        }
        if (dp[(i - 1) * cols + j] >= dp[i * cols + j - 1]) {
            --i;
            continue;
        }
        --j;
    }
    return flags;
}

void collectSpans(const QVector<DiffInternal::TokenSpan>& toks,
                  const QVector<int>& matched, QVector<DiffSpan>* out)
{
    for (int i = 0; i < toks.size(); ++i) {
        if (matched.at(i) != 0) {
            continue;
        }
        const DiffSpan sp{ toks.at(i).start, toks.at(i).len };
        const bool joins = !out->isEmpty()
            && out->last().start + out->last().len >= sp.start;
        if (joins) {
            DiffSpan& last = (*out)[out->size() - 1];
            const int end = qMax(last.start + last.len, sp.start + sp.len);
            last.len = end - last.start;
            continue;
        }
        out->append(sp);
    }
}

void wholeLine(const QVector<DiffInternal::TokenSpan>& toks,
               QVector<DiffSpan>* out)
{
    if (toks.isEmpty()) {
        return;
    }
    const int s = toks.first().start;
    const int e = toks.last().start + toks.last().len;
    out->append(DiffSpan{ s, e - s });
}
}  // namespace

void DiffInternal::wordSpans(const QString& left, const QString& right,
                             bool, QVector<DiffSpan>* leftSpans,
                             QVector<DiffSpan>* rightSpans)
{
    leftSpans->clear();
    rightSpans->clear();
    const QVector<TokenSpan> a = tokenize(left);
    const QVector<TokenSpan> b = tokenize(right);
    if (a.isEmpty() && b.isEmpty()) {
        return;
    }
    const bool tooBig = qint64(a.size()) * b.size() > kMaxWordCells;
    if (tooBig) {
        wholeLine(a, leftSpans);
        wholeLine(b, rightSpans);
        return;
    }
    collectSpans(a, lcsMatched(a, b, false), leftSpans);
    collectSpans(b, lcsMatched(a, b, true), rightSpans);
}
