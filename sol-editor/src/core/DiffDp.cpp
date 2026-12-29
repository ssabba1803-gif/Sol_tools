#include <QtGlobal>
#include <algorithm>

#include "DiffInternal.h"

namespace {
constexpr qint64 kMaxDpCells = 4000000;

QVector<QPair<int, int>> middleMatches(const QStringList& a,
                                       const QStringList& b)
{
    QVector<QPair<int, int>> mid;
    const bool myersOk = DiffInternal::myersCapped(a, b, &mid);
    if (myersOk) {
        return mid;
    }
    const qint64 cells = qint64(a.size()) * b.size();
    return cells <= kMaxDpCells ? DiffInternal::dpMatches(a, b)
                                : DiffInternal::patienceMatches(a, b);
}
}  // namespace

QVector<QPair<int, int>> DiffInternal::dpMatches(const QStringList& a,
                                                 const QStringList& b)
{
    const int n = a.size();
    const int m = b.size();
    const int w = m + 1;
    QVector<quint16> t((n + 1) * w, 0);
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= m; ++j) {
            if (a.at(i - 1) == b.at(j - 1)) {
                t[i * w + j] = quint16(t[(i - 1) * w + j - 1] + 1);
                continue;
            }
            const quint16 up = t[(i - 1) * w + j];
            const quint16 lf = t[i * w + j - 1];
            t[i * w + j] = up >= lf ? up : lf;
        }
    }
    QVector<QPair<int, int>> out;
    int i = n;
    int j = m;
    while (i > 0 && j > 0) {
        if (a.at(i - 1) == b.at(j - 1)) {
            out.append({ i - 1, j - 1 });
            --i;
            --j;
            continue;
        }
        if (t[(i - 1) * w + j] >= t[i * w + j - 1]) {
            --i;
            continue;
        }
        --j;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

QVector<QPair<int, int>> DiffInternal::myersMatches(const QStringList& a,
                                                    const QStringList& b)
{
    QVector<QPair<int, int>> out;
    const int n0 = a.size();
    const int m0 = b.size();
    int p = 0;
    while (p < n0 && p < m0 && a.at(p) == b.at(p)) {
        out.append({ p, p });
        ++p;
    }
    int s = 0;
    while (s < n0 - p && s < m0 - p
           && a.at(n0 - 1 - s) == b.at(m0 - 1 - s)) {
        ++s;
    }
    const int n = n0 - p - s;
    const int m = m0 - p - s;
    const bool hasMiddle = n > 0 && m > 0;
    if (hasMiddle) {
        const QVector<QPair<int, int>> mid =
            middleMatches(a.mid(p, n), b.mid(p, m));
        for (const QPair<int, int>& q : mid) {
            out.append({ q.first + p, q.second + p });
        }
    }
    for (int t = 0; t < s; ++t) {
        out.append({ n0 - s + t, m0 - s + t });
    }
    return out;
}
