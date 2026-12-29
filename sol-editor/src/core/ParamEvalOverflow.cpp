#include "ParamEvalInternal.h"

#include <climits>

namespace ParamEvalInternal {
bool addOverflow(qint64 a, qint64 b, qint64* r)
{
    if (b > 0 && a > LLONG_MAX - b) {
        return true;
    }
    if (b < 0 && a < LLONG_MIN - b) {
        return true;
    }
    *r = a + b;
    return false;
}

bool subOverflow(qint64 a, qint64 b, qint64* r)
{
    if (b < 0 && a > LLONG_MAX + b) {
        return true;
    }
    if (b > 0 && a < LLONG_MIN + b) {
        return true;
    }
    *r = a - b;
    return false;
}

bool mulOverflow(qint64 a, qint64 b, qint64* r)
{
    if (a == 0 || b == 0) {
        *r = 0;
        return false;
    }
    if (a == LLONG_MIN && b == -1) {
        return true;
    }
    if (b == LLONG_MIN && a == -1) {
        return true;
    }
    if (a > 0 && b > 0 && a > LLONG_MAX / b) {
        return true;
    }
    if (a > 0 && b < 0 && b < LLONG_MIN / a) {
        return true;
    }
    if (a < 0 && b > 0 && a < LLONG_MIN / b) {
        return true;
    }
    if (a < 0 && b < 0 && a < LLONG_MAX / b) {
        return true;
    }
    *r = a * b;
    return false;
}

bool lshiftOverflow(qint64 a, qint64 b, qint64* r)
{
    if (b < 0 || b > 63) {
        return true;
    }
    const int n = int(b);
    const qint64 lim = n == 0 ? LLONG_MAX : (LLONG_MAX >> n);
    if (a > lim || a < -lim - 1) {
        return true;
    }
    *r = qint64(quint64(a) << n);
    return false;
}

qint64 plusChecked(qint64 a, qint64 b, bool* ok)
{
    qint64 r = 0;
    if (addOverflow(a, b, &r)) {
        *ok = false;
    }
    return r;
}

qint64 minusChecked(qint64 a, qint64 b, bool* ok)
{
    qint64 r = 0;
    if (subOverflow(a, b, &r)) {
        *ok = false;
    }
    return r;
}

qint64 mulChecked(qint64 a, qint64 b, bool* ok)
{
    qint64 r = 0;
    if (mulOverflow(a, b, &r)) {
        *ok = false;
    }
    return r;
}

qint64 lshiftChecked(qint64 a, qint64 b, bool* ok)
{
    qint64 r = 0;
    if (lshiftOverflow(a, b, &r)) {
        *ok = false;
    }
    return r;
}

qint64 rshiftChecked(qint64 a, qint64 b, bool* ok)
{
    if (b < 0 || b > 63) {
        *ok = false;
        return 0;
    }
    return a >> int(b);
}

}  // namespace ParamEvalInternal
