#include <QHash>

#include "DiffInternal.h"

namespace {
bool isIdChar(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_')
        || c == QLatin1Char('$');
}
}  // namespace

QString DiffInternal::lineKey(const QString& line, bool ignoreWs)
{
    if (line.trimmed().isEmpty()) {
        return QStringLiteral("\x01");
    }
    if (!ignoreWs) {
        return line;
    }
    QString out;
    out.reserve(line.size());
    for (const QChar c : line) {
        if (!c.isSpace()) {
            out.append(c);
        }
    }
    return out;
}

bool DiffInternal::lineEqual(const QString& a, const QString& b,
                             bool ignoreWs)
{
    return lineKey(a, ignoreWs) == lineKey(b, ignoreWs);
}

QVector<DiffInternal::TokenSpan> DiffInternal::tokenize(const QString& line)
{
    QVector<TokenSpan> out;
    int i = 0;
    const int n = line.size();
    while (i < n) {
        const QChar c = line.at(i);
        if (c.isSpace()) {
            ++i;
            continue;
        }
        const int s = i;
        if (isIdChar(c)) {
            while (i < n && isIdChar(line.at(i))) {
                ++i;
            }
        } else {
            ++i;
        }
        TokenSpan t;
        t.start = s;
        t.len = i - s;
        t.text = line.mid(s, t.len);
        out.append(t);
    }
    return out;
}

double DiffInternal::lineSimilarity(const QString& a, const QString& b)
{
    if (lineKey(a, true) == lineKey(b, true)) {
        return 1.0;
    }
    const QVector<TokenSpan> ta = tokenize(a);
    const QVector<TokenSpan> tb = tokenize(b);
    if (ta.isEmpty() || tb.isEmpty()) {
        return 0.0;
    }
    QHash<QString, int> bag;
    for (const TokenSpan& t : ta) {
        bag[t.text] += 1;
    }
    int common = 0;
    for (const TokenSpan& t : tb) {
        auto it = bag.find(t.text);
        const bool usable = it != bag.end() && it.value() > 0;
        if (usable) {
            ++common;
            --it.value();
        }
    }
    return 2.0 * double(common) / double(ta.size() + tb.size());
}
