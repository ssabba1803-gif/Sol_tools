#include "RtlAlignInternal.h"

bool rtlPortConsumeType(QString* rest, QString* type);

namespace {
bool takeRange(QString* rest, QString* range)
{
    if (!rest->startsWith(QLatin1Char('['))) {
        return true;
    }
    const int close = rest->indexOf(QLatin1Char(']'));
    if (close < 0) {
        return false;
    }
    *range = rest->left(close + 1).trimmed();
    *rest = rest->mid(close + 1).trimmed();
    return true;
}
}  // namespace

bool rtlParsePort(const QString& body, int end, QStringList* f)
{
    const QString kw = body.left(end);
    if (!rtlIsPortKw(kw)) {
        return false;
    }
    QString rest = body.mid(end).trimmed();
    QString type;
    rtlPortConsumeType(&rest, &type);
    QString range;
    if (!takeRange(&rest, &range)) {
        return false;
    }
    if (rest.isEmpty()) {
        return false;
    }
    *f = { kw, type, range, rest };
    return true;
}

bool rtlParseDecl(const QString& body, int end, QStringList* f)
{
    QString kw = body.left(end);
    if (!rtlIsDeclKw(kw)) {
        return false;
    }
    QString rest = body.mid(end).trimmed();
    while (!rest.isEmpty() && !rest.startsWith(QLatin1Char('['))) {
        int we = 0;
        const QString word = rtlReadWord(rest, 0, &we);
        if (word != QLatin1String("signed")
            && word != QLatin1String("unsigned")) {
            break;
        }
        kw += QStringLiteral(" ") + word;
        rest = rest.mid(we).trimmed();
    }
    QString range;
    if (!takeRange(&rest, &range)) {
        return false;
    }
    if (rest.isEmpty()) {
        return false;
    }
    *f = { kw, range, rest };
    return true;
}

bool rtlParseAssign(const QString& body, QStringList* f)
{
    const int end = 6;
    if (!body.startsWith(QLatin1String("assign"))) {
        return false;
    }
    if (body.size() > end && rtlIsWordChar(body.at(end))) {
        return false;
    }
    const QString rest = body.mid(end).trimmed();
    const int eq = rtlFindAssignEq(rest);
    if (eq <= 0) {
        return false;
    }
    const QString lhs = rest.left(eq).trimmed();
    const QString rhs = rest.mid(eq + 1).trimmed();
    if (lhs.isEmpty() || rhs.isEmpty()) {
        return false;
    }
    *f = { lhs, rhs };
    return true;
}
