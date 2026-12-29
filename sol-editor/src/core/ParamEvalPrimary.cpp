#include "ParamEvalInternal.h"

namespace ParamEvalInternal {
namespace {
qint64 clog2Value(qint64 v)
{
    if (v <= 1) {
        return 0;
    }
    qint64 r = 0;
    qint64 n = v - 1;
    while (n > 0) {
        ++r;
        n >>= 1;
    }
    return r;
}

qint64 parseClog2(PState* st)
{
    const bool open = pAccept(st, QStringLiteral("("));
    if (!open) {
        st->ok = false;
        return 0;
    }
    const qint64 arg = parseTernary(st);
    const bool close = pAccept(st, QStringLiteral(")"));
    if (!close) {
        st->ok = false;
        return 0;
    }
    return clog2Value(arg);
}

qint64 parseIdent(PState* st)
{
    const QString name = pCur(*st)->text;
    ++st->pos;
    if (name == QLatin1String("$clog2")) {
        return parseClog2(st);
    }
    const auto it = st->env.constFind(name);
    if (it == st->env.constEnd()) {
        st->ok = false;
        return 0;
    }
    return it.value();
}

qint64 parseParen(PState* st)
{
    const bool open = pAccept(st, QStringLiteral("("));
    if (!open) {
        st->ok = false;
        return 0;
    }
    const qint64 v = parseTernary(st);
    const bool close = pAccept(st, QStringLiteral(")"));
    if (!close) {
        st->ok = false;
        return 0;
    }
    return v;
}
}  // namespace

qint64 parsePrimary(PState* st)
{
    const PDepth guard(st);
    if (!guard.allowed) {
        return 0;
    }
    const PToken* c = pCur(*st);
    if (!c) {
        st->ok = false;
        return 0;
    }
    if (c->num) {
        ++st->pos;
        return c->val;
    }
    if (c->ident) {
        return parseIdent(st);
    }
    return parseParen(st);
}
}  // namespace ParamEvalInternal
