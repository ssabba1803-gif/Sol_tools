#pragma once

#include <QHash>
#include <QString>
#include <QVector>

#include "ParamEval.h"

// Internal lexer/parser pieces for ParamEval (split across small TUs).
namespace ParamEvalInternal {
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
    bool ok = true;
};

QVector<PToken> lex(const QString& s, bool* ok);
int opPrec(const QString& s);
qint64 applyOp(const QString& op, qint64 a, qint64 b, bool* ok);
const PToken* pCur(const PState& st);
bool pAccept(PState* st, const QString& op);
qint64 parseTernary(PState* st);
qint64 parseBinary(PState* st, int minPrec);
qint64 parseUnary(PState* st);
qint64 parsePrimary(PState* st);
}  // namespace ParamEvalInternal
