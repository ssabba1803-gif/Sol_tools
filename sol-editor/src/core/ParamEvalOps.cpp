#include "ParamEvalInternal.h"

#include <climits>

namespace ParamEvalInternal {
int opPrec(const QString& s)
{
    if (s == QLatin1String("||")) {
        return 1;
    }
    if (s == QLatin1String("&&")) {
        return 2;
    }
    if (s == QLatin1String("|")) {
        return 3;
    }
    if (s == QLatin1String("^")) {
        return 4;
    }
    if (s == QLatin1String("&")) {
        return 5;
    }
    if (s == QLatin1String("==") || s == QLatin1String("!=")) {
        return 6;
    }
    if (s == QLatin1String("<") || s == QLatin1String("<=")
        || s == QLatin1String(">") || s == QLatin1String(">=")) {
        return 7;
    }
    if (s == QLatin1String("<<") || s == QLatin1String(">>")) {
        return 8;
    }
    if (s == QLatin1String("+") || s == QLatin1String("-")) {
        return 9;
    }
    if (s == QLatin1String("*") || s == QLatin1String("/")
        || s == QLatin1String("%")) {
        return 10;
    }
    return 0;
}

qint64 applyOp(const QString& op, qint64 a, qint64 b, bool* ok)
{
    if (op == QLatin1String("+")) {
        return plusChecked(a, b, ok);
    }
    if (op == QLatin1String("-")) {
        return minusChecked(a, b, ok);
    }
    if (op == QLatin1String("*")) {
        return mulChecked(a, b, ok);
    }
    const bool div = op == QLatin1String("/") || op == QLatin1String("%");
    if (div && b == 0) {
        *ok = false;
        return 0;
    }
    if (div && a == LLONG_MIN && b == -1) {
        *ok = false;
        return 0;
    }
    if (div) {
        return op == QLatin1String("/") ? (a / b) : (a % b);
    }
    if (op == QLatin1String("<<")) {
        return lshiftChecked(a, b, ok);
    }
    if (op == QLatin1String(">>")) {
        return rshiftChecked(a, b, ok);
    }
    if (op == QLatin1String("&")) {
        return a & b;
    }
    if (op == QLatin1String("|")) {
        return a | b;
    }
    if (op == QLatin1String("^")) {
        return a ^ b;
    }
    if (op == QLatin1String("==")) {
        return a == b ? 1 : 0;
    }
    if (op == QLatin1String("!=")) {
        return a != b ? 1 : 0;
    }
    if (op == QLatin1String("<")) {
        return a < b ? 1 : 0;
    }
    if (op == QLatin1String("<=")) {
        return a <= b ? 1 : 0;
    }
    if (op == QLatin1String(">")) {
        return a > b ? 1 : 0;
    }
    if (op == QLatin1String(">=")) {
        return a >= b ? 1 : 0;
    }
    if (op == QLatin1String("&&")) {
        return (a != 0 && b != 0) ? 1 : 0;
    }
    if (op == QLatin1String("||")) {
        return (a != 0 || b != 0) ? 1 : 0;
    }
    *ok = false;
    return 0;
}
}  // namespace ParamEvalInternal
