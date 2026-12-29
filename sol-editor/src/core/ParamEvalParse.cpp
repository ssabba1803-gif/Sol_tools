#include "ParamEvalInternal.h"

#include <climits>

namespace ParamEvalInternal {
const PToken* pCur(const PState& st)
{
    return st.pos < st.toks.size() ? &st.toks.at(st.pos) : nullptr;
}

bool pAccept(PState* st, const QString& op)
{
    const PToken* c = pCur(*st);
    const bool hit = c != nullptr && !c->ident && !c->num && c->text == op;
    if (hit) {
        ++st->pos;
    }
    return hit;
}

namespace {
qint64 negChecked(qint64 v, PState* st)
{
    if (v == LLONG_MIN) {
        st->ok = false;
        return 0;
    }
    return -v;
}
}  // namespace

qint64 parseTernary(PState* st)
{
    const PDepth guard(st);
    if (!guard.allowed) {
        return 0;
    }
    const qint64 cond = parseBinary(st, 1);
    if (!st->ok) {
        return 0;
    }
    if (!pAccept(st, QStringLiteral("?"))) {
        return cond;
    }
    const qint64 a = parseTernary(st);
    const bool colon = pAccept(st, QStringLiteral(":"));
    if (!colon) {
        st->ok = false;
        return 0;
    }
    const qint64 b = parseTernary(st);
    return cond != 0 ? a : b;
}

qint64 parseBinary(PState* st, int minPrec)
{
    qint64 lhs = parseUnary(st);
    while (st->ok) {
        const PToken* c = pCur(*st);
        if (!c || c->ident || c->num) {
            break;
        }
        const int p = opPrec(c->text);
        if (p == 0 || p < minPrec) {
            break;
        }
        const QString op = c->text;
        ++st->pos;
        const qint64 rhs = parseBinary(st, p + 1);
        if (!st->ok) {
            return 0;
        }
        lhs = applyOp(op, lhs, rhs, &st->ok);
    }
    return lhs;
}

qint64 parseUnary(PState* st)
{
    const PDepth guard(st);
    if (!guard.allowed) {
        return 0;
    }
    if (pAccept(st, QStringLiteral("-"))) {
        return negChecked(parseUnary(st), st);
    }
    if (pAccept(st, QStringLiteral("+"))) {
        return parseUnary(st);
    }
    if (pAccept(st, QStringLiteral("~"))) {
        return ~parseUnary(st);
    }
    if (pAccept(st, QStringLiteral("!"))) {
        return parseUnary(st) == 0 ? 1 : 0;
    }
    return parsePrimary(st);
}
}  // namespace ParamEvalInternal

ParamEval::Result ParamEval::eval(const QString& expr,
                                  const QHash<QString, qint64>& env)
{
    Result res;
    bool lexOk = true;
    const QVector<ParamEvalInternal::PToken> toks =
        ParamEvalInternal::lex(expr, &lexOk);
    if (!lexOk || toks.isEmpty()) {
        return res;
    }
    ParamEvalInternal::PState st{ toks, env };
    const qint64 v = ParamEvalInternal::parseTernary(&st);
    const bool clean = st.ok && st.pos == toks.size();
    if (!clean) {
        return res;
    }
    res.ok = true;
    res.value = v;
    return res;
}
