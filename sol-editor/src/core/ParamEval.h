#pragma once

#include <QHash>
#include <QString>

// Tiny Verilog constant-expression evaluator for parameter hover tips.
namespace ParamEval {
struct Result {
    bool ok = false;
    qint64 value = 0;
};

// Parses 16'h1F40 / 8'b1010_0101 / 32'd8000 / 0x1F40 / 0b101 / decimal.
// *bits receives the explicit bit width (0 when unsized).
bool parseNumber(const QString& tok, qint64* value, int* bits = nullptr);

// Evaluates + - * / % << >> & | ^ ~ ! comparisons, ?: and $clog2().
Result eval(const QString& expr, const QHash<QString, qint64>& env);

// "8000 (0x1F40)"
QString decHex(qint64 value);

// "0001_1111_0100_0000" grouped into nibbles from the MSB.
QString groupedBinary(quint64 value, int bits);

// Resolves expressions that reference other parameters (iterative fixpoint).
QHash<QString, qint64> resolveAll(const QHash<QString, QString>& exprs);
}  // namespace ParamEval
