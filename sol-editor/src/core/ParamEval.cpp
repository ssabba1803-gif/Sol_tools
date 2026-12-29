#include "ParamEval.h"

namespace {
bool storeOut(qint64* value, qint64 v, int* bits, int b)
{
    if (value) {
        *value = v;
    }
    if (bits) {
        *bits = b;
    }
    return true;
}

bool parseBaseDigits(QChar base, const QString& digits, qint64* out)
{
    const bool bad = digits.isEmpty() || digits.contains(QLatin1Char('x'))
        || digits.contains(QLatin1Char('z'))
        || digits.contains(QLatin1Char('?'));
    if (bad) {
        return false;
    }
    int radix = 10;
    if (base == QLatin1Char('h')) {
        radix = 16;
    } else if (base == QLatin1Char('b')) {
        radix = 2;
    } else if (base == QLatin1Char('o')) {
        radix = 8;
    } else if (base != QLatin1Char('d')) {
        return false;
    }
    bool ok = false;
    const qint64 v = digits.toLongLong(&ok, radix);
    if (!ok) {
        return false;
    }
    *out = v;
    return true;
}

bool parseLiteralBody(const QString& t, int quote, qint64* v, int* bits)
{
    const QString sizeStr = t.left(quote);
    bool ok = true;
    const int sb = sizeStr.isEmpty() ? 0 : sizeStr.toInt(&ok);
    if (!ok || sb < 0) {
        return false;
    }
    QString rest = t.mid(quote + 1);
    if (rest.startsWith(QLatin1Char('s'), Qt::CaseInsensitive)) {
        rest = rest.mid(1);
    }
    if (rest.isEmpty()) {
        return false;
    }
    const QChar base = rest.at(0).toLower();
    const bool parsed = parseBaseDigits(base, rest.mid(1).toLower(), v);
    if (!parsed) {
        return false;
    }
    *bits = sb;
    return true;
}
}  // namespace

bool ParamEval::parseNumber(const QString& tok, qint64* value, int* bits)
{
    QString t = tok.trimmed();
    t.remove(QLatin1Char('_'));
    if (t.isEmpty()) {
        return false;
    }
    qint64 v = 0;
    int b = 0;
    const int quote = int(t.indexOf(QLatin1Char('\'')));
    if (quote >= 0) {
        const bool ok = parseLiteralBody(t, quote, &v, &b);
        return ok ? storeOut(value, v, bits, b) : false;
    }
    const bool hex = t.startsWith(QLatin1String("0x"), Qt::CaseInsensitive);
    const bool bin = t.startsWith(QLatin1String("0b"), Qt::CaseInsensitive);
    bool ok = false;
    if (hex || bin) {
        v = t.mid(2).toLongLong(&ok, hex ? 16 : 2);
        b = (t.size() - 2) * (hex ? 4 : 1);
        return ok ? storeOut(value, v, bits, b) : false;
    }
    v = t.toLongLong(&ok, 10);
    return ok ? storeOut(value, v, bits, 0) : false;
}
