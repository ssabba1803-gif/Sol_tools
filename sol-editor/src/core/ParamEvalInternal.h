#pragma once

#include <QHash>
#include <QString>
#include <QVector>

#include "ParamEval.h"

// Internal lexer/parser pieces for ParamEval (split across small TUs).
namespace ParamEvalInternal {
inline constexpr int kMaxDepth = 64;

struct PToken {
    QString text;
    bool ident = false;
    bool num = false;
    qint64 val = 0;
};

struct PState {
    const QVector<PToken>& toks;
    const QHash<QString, qint64>& env;
    int pos = 0;
    int depth = 0;
    bool ok = true;
};

// RAII recursion depth guard; exceeding kMaxDepth fails the evaluation.
struct PDepth {
    PState* st;
    bool allowed;
    explicit PDepth(PState* s) : st(s)
    {
        allowed = ++st->depth <= kMaxDepth;
        if (!allowed) {
            st->ok = false;
        }
    }
    ~PDepth() { --st->depth; }
};

QVector<PToken> lex(const QString& s, bool* ok);
int opPrec(const QString& s);
qint64 applyOp(const QString& op, qint64 a, qint64 b, bool* ok);
bool addOverflow(qint64 a, qint64 b, qint64* r);
bool subOverflow(qint64 a, qint64 b, qint64* r);
bool mulOverflow(qint64 a, qint64 b, qint64* r);
bool lshiftOverflow(qint64 a, qint64 b, qint64* r);
qint64 plusChecked(qint64 a, qint64 b, bool* ok);
qint64 minusChecked(qint64 a, qint64 b, bool* ok);
qint64 mulChecked(qint64 a, qint64 b, bool* ok);
qint64 lshiftChecked(qint64 a, qint64 b, bool* ok);
qint64 rshiftChecked(qint64 a, qint64 b, bool* ok);
const PToken* pCur(const PState& st);
bool pAccept(PState* st, const QString& op);
qint64 parseTernary(PState* st);
qint64 parseBinary(PState* st, int minPrec);
qint64 parseUnary(PState* st);
qint64 parsePrimary(PState* st);
}  // namespace ParamEvalInternal
