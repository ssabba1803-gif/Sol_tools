#include "ParamEvalInternal.h"

namespace ParamEvalInternal {
namespace {
bool isIdStart(QChar c)
{
    return c.isLetter() || c == QLatin1Char('_') || c == QLatin1Char('$');
}

bool isIdBody(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_')
        || c == QLatin1Char('$');
}

bool isHexHead(const QString& s, int st, int i)
{
    return i == st + 1 && s.at(st) == QLatin1Char('0') && i < s.size()
        && (s.at(i) == QLatin1Char('x') || s.at(i) == QLatin1Char('X'));
}

bool appendNumber(const QString& s, int* ip, QVector<PToken>* out)
{
    const int n = s.size();
    int i = *ip;
    const int st = i;
    while (i < n && (s.at(i).isDigit() || s.at(i) == QLatin1Char('_'))) {
        ++i;
    }
    const bool hexHead = isHexHead(s, st, i);
    if (hexHead) {
        ++i;
        while (i < n && (s.at(i).isLetterOrNumber()
                         || s.at(i) == QLatin1Char('_'))) {
            ++i;
        }
    }
    const bool quote = !hexHead && i < n && s.at(i) == QLatin1Char('\'');
    if (quote) {
        ++i;
    }
    const bool sgn = quote && i < n
        && (s.at(i) == QLatin1Char('s') || s.at(i) == QLatin1Char('S'));
    i += sgn ? 1 : 0;
    const bool baseLetter = quote && i < n && s.at(i).isLetter();
    i += baseLetter ? 1 : 0;
    while (quote && i < n && (s.at(i).isLetterOrNumber()
                              || s.at(i) == QLatin1Char('_')
                              || s.at(i) == QLatin1Char('?'))) {
        ++i;
    }
    PToken t;
    t.text = s.mid(st, i - st);
    t.num = true;
    qint64 v = 0;
    const bool parsed = ParamEval::parseNumber(t.text, &v);
    if (!parsed) {
        return false;
    }
    t.val = v;
    out->append(t);
    *ip = i;
    return true;
}

bool isPairOp(const QString& two)
{
    return two == QLatin1String("||") || two == QLatin1String("&&")
        || two == QLatin1String("==") || two == QLatin1String("!=")
        || two == QLatin1String("<=") || two == QLatin1String(">=")
        || two == QLatin1String("<<") || two == QLatin1String(">>");
}
}  // namespace

QVector<PToken> lex(const QString& s, bool* ok)
{
    QVector<PToken> out;
    int i = 0;
    const int n = s.size();
    while (i < n) {
        const QChar c = s.at(i);
        if (c.isSpace()) {
            ++i;
            continue;
        }
        if (isIdStart(c)) {
            const int st = i;
            while (i < n && isIdBody(s.at(i))) {
                ++i;
            }
            PToken t;
            t.text = s.mid(st, i - st);
            t.ident = true;
            out.append(t);
            continue;
        }
        const bool isNum = c.isDigit();
        const bool okNum = !isNum || appendNumber(s, &i, &out);
        if (!okNum) {
            *ok = false;
            return out;
        }
        if (isNum) {
            continue;
        }
        const QString two = s.mid(i, 2);
        if (isPairOp(two)) {
            PToken t;
            t.text = two;
            out.append(t);
            i += 2;
            continue;
        }
        const QString allowed = QStringLiteral("+-*/%&|^~!?:()<>");
        if (!allowed.contains(c)) {
            *ok = false;
            return out;
        }
        PToken t;
        t.text = QString(c);
        out.append(t);
        ++i;
    }
    return out;
}
}  // namespace ParamEvalInternal
