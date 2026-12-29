#include <QHash>
#include <algorithm>

#include "DiffInternal.h"

namespace {
constexpr int kMaxMyersD = 600;
}  // namespace

bool DiffInternal::myersCapped(const QStringList& a, const QStringList& b,
                               QVector<QPair<int, int>>* out)
{
    const int n = a.size();
    const int m = b.size();
    out->clear();
    if (n == 0 || m == 0) {
        return true;
    }
    const int width = 2 * kMaxMyersD + 1;
    const int off = kMaxMyersD;
    QVector<int> v(width, 0);
    QVector<QVector<int>> trace;
    const int limit = qMin(n + m, kMaxMyersD);
    int found = -1;
    for (int d = 0; d <= limit; ++d) {
        trace.append(v);
        for (int k = -d; k <= d; k += 2) {
            const bool down = k == -d
                || (k != d && v.at(off + k - 1) < v.at(off + k + 1));
            int x = down ? v.at(off + k + 1) : v.at(off + k - 1) + 1;
            int y = x - k;
            while (x < n && y < m && a.at(x) == b.at(y)) {
                ++x;
                ++y;
            }
            v[off + k] = x;
            if (x >= n && y >= m) {
                found = d;
                break;
            }
        }
        if (found >= 0) {
            break;
        }
    }
    if (found < 0) {
        return false;
    }
    int x = n;
    int y = m;
    for (int d = found; d > 0; --d) {
        const QVector<int>& pv = trace.at(d);
        const int k = x - y;
        const bool down = k == -d
            || (k != d && pv.at(off + k - 1) < pv.at(off + k + 1));
        const int prevK = down ? k + 1 : k - 1;
        const int prevX = pv.at(off + prevK);
        const int prevY = prevX - prevK;
        while (x > prevX && y > prevY) {
            out->append({ x - 1, y - 1 });
            --x;
            --y;
        }
        x = prevX;
        y = prevY;
    }
    while (x > 0 && y > 0) {
        out->append({ x - 1, y - 1 });
        --x;
        --y;
    }
    std::reverse(out->begin(), out->end());
    return true;
}

QVector<QPair<int, int>> DiffInternal::patienceMatches(const QStringList& a,
                                                       const QStringList& b)
{
    QHash<QString, int> ca;
    QHash<QString, int> cb;
    QHash<QString, int> ia;
    QHash<QString, int> ib;
    for (int i = 0; i < a.size(); ++i) {
        ca[a.at(i)] += 1;
        ia.insert(a.at(i), i);
    }
    for (int j = 0; j < b.size(); ++j) {
        cb[b.at(j)] += 1;
        ib.insert(b.at(j), j);
    }
    QVector<QPair<int, int>> anchors;
    for (auto it = ia.cbegin(); it != ia.cend(); ++it) {
        const bool unique = ca.value(it.key()) == 1
            && cb.value(it.key()) == 1;
        if (unique) {
            anchors.append({ it.value(), ib.value(it.key()) });
        }
    }
    std::sort(anchors.begin(), anchors.end());
    QVector<int> tails;
    QVector<int> tailPos;
    QVector<int> prev(anchors.size(), -1);
    for (int i = 0; i < anchors.size(); ++i) {
        const int j = anchors.at(i).second;
        const auto it = std::lower_bound(tails.begin(), tails.end(), j);
        const int pos = int(it - tails.begin());
        if (it == tails.end()) {
            tails.append(j);
            tailPos.append(i);
        } else {
            *it = j;
            tailPos[pos] = i;
        }
        prev[i] = pos > 0 ? tailPos.at(pos - 1) : -1;
    }
    QVector<QPair<int, int>> out;
    int cur = tailPos.isEmpty() ? -1 : tailPos.last();
    while (cur >= 0) {
        out.append(anchors.at(cur));
        cur = prev.at(cur);
    }
    std::reverse(out.begin(), out.end());
    return out;
}
