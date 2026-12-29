#include "ParamEval.h"

QString ParamEval::decHex(qint64 value)
{
    const quint64 bits = quint64(value);
    return QStringLiteral("%1 (0x%2)")
        .arg(value)
        .arg(QString::number(bits, 16).toUpper());
}

QString ParamEval::groupedBinary(quint64 value, int bits)
{
    const bool autoBits = bits <= 0;
    if (autoBits) {
        int need = 0;
        quint64 tmp = value;
        while (tmp > 0) {
            ++need;
            tmp >>= 1;
        }
        bits = qMax(4, ((need + 3) / 4) * 4);
    }
    bits = qBound(1, bits, 64);
    QString raw;
    raw.reserve(bits);
    for (int i = bits - 1; i >= 0; --i) {
        const quint64 bit = (value >> i) & 1u;
        raw.append(bit ? QLatin1Char('1') : QLatin1Char('0'));
    }
    QString out;
    int first = bits % 4;
    if (first == 0) {
        first = 4;
    }
    int i = 0;
    while (i < bits) {
        const int chunk = (i == 0) ? first : 4;
        if (i > 0) {
            out.append(QLatin1Char('_'));
        }
        out.append(raw.mid(i, chunk));
        i += chunk;
    }
    return out;
}

QHash<QString, qint64> ParamEval::resolveAll(
    const QHash<QString, QString>& exprs)
{
    QHash<QString, qint64> env;
    const int passes = qMin(exprs.size() + 1, 16);
    for (int pass = 0; pass < passes; ++pass) {
        bool added = false;
        for (auto it = exprs.cbegin(); it != exprs.cend(); ++it) {
            if (env.contains(it.key())) {
                continue;
            }
            const Result r = eval(it.value(), env);
            if (!r.ok) {
                continue;
            }
            env.insert(it.key(), r.value);
            added = true;
        }
        if (!added) {
            break;
        }
    }
    return env;
}
