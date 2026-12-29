#include "VerilogHighlighterInternal.h"

namespace {
bool isBaseLetter(QChar c)
{
    const ushort u = c.unicode();
    return u == 'b' || u == 'B' || u == 'o' || u == 'O' || u == 'd'
        || u == 'D' || u == 'h' || u == 'H';
}

bool isBasedDigit(QChar c)
{
    const ushort u = c.unicode();
    const bool hex = (u >= 'a' && u <= 'f') || (u >= 'A' && u <= 'F');
    const bool special = u == 'x' || u == 'X' || u == 'z' || u == 'Z'
        || u == '_' || u == '?';
    return c.isDigit() || hex || special;
}

int scanBasedTail(const QString& text, int j)
{
    const int n = text.size();
    if (j >= n || text.at(j) != QLatin1Char('\'')) {
        return 0;
    }
    int b = j + 1;
    if (b < n && (text.at(b) == 's' || text.at(b) == 'S')) {
        ++b;
    }
    if (b >= n || !isBaseLetter(text.at(b))) {
        return 0;
    }
    int p = b + 1;
    while (p < n && isBasedDigit(text.at(p))) {
        ++p;
    }
    return p > b + 1 ? p - j : 0;
}

int scanUnsizedQuote(const QString& text, int i)
{
    const int n = text.size();
    int k = i + 1;
    const bool signedLit =
        k < n && (text.at(k) == 's' || text.at(k) == 'S');
    k += signedLit ? 1 : 0;
    if (k >= n) {
        return 0;
    }
    if (isBaseLetter(text.at(k))) {
        int p = k + 1;
        while (p < n && isBasedDigit(text.at(p))) {
            ++p;
        }
        return p > k + 1 ? p - i : 0;
    }
    const ushort u = text.at(k).unicode();
    const bool one = !signedLit
        && (u == '0' || u == '1' || u == 'x' || u == 'X' || u == 'z'
            || u == 'Z');
    return one ? 2 : 0;
}

int scanDigitNumber(const QString& text, int i)
{
    const int n = text.size();
    int j = i;
    while (j < n && (text.at(j).isDigit()
                     || text.at(j) == QLatin1Char('_'))) {
        ++j;
    }
    const int tail = scanBasedTail(text, j);
    if (tail > 0) {
        return (j - i) + tail;
    }
    if (j < n && text.at(j) == QLatin1Char('\'')) {
        return j - i;
    }
    int end = j;
    const bool frac = end + 1 < n && text.at(end) == QLatin1Char('.')
        && text.at(end + 1).isDigit();
    end += frac ? 2 : 0;
    while (frac && end < n
           && (text.at(end).isDigit()
               || text.at(end) == QLatin1Char('_'))) {
        ++end;
    }
    if (end < n && (text.at(end) == 'e' || text.at(end) == 'E')) {
        int e = end + 1;
        const bool sign =
            e < n && (text.at(e) == '+' || text.at(e) == '-');
        e += sign ? 1 : 0;
        int d = e;
        while (d < n && text.at(d).isDigit()) {
            ++d;
        }
        end = d > e ? d : end;
    }
    return end - i;
}
}  // namespace

int scanVerilogNumber(const QString& text, int i)
{
    if (text.at(i) == QLatin1Char('\'')) {
        return scanUnsizedQuote(text, i);
    }
    return scanDigitNumber(text, i);
}
