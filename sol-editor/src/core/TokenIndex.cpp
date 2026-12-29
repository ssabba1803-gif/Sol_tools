#include "TokenIndex.h"

namespace {
void setInt(int* out, int value)
{
    if (out) {
        *out = value;
    }
}
}  // namespace

bool TokenIndex::isTokenChar(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_')
        || c == QLatin1Char('$');
}

QString TokenIndex::tokenAt(const QString& line, int col, int* start, int* len)
{
    const int n = line.size();
    if (n == 0) {
        setInt(start, 0);
        setInt(len, 0);
        return QString();
    }
    int c = qBound(0, col, n);
    if (c == n) {
        --c;
    }
    if (!isTokenChar(line.at(c)) && c > 0 && isTokenChar(line.at(c - 1))) {
        --c;
    }
    if (!isTokenChar(line.at(c))) {
        setInt(start, c);
        setInt(len, 0);
        return QString();
    }
    int left = c;
    while (left > 0 && isTokenChar(line.at(left - 1))) {
        --left;
    }
    int right = c + 1;
    while (right < n && isTokenChar(line.at(right))) {
        ++right;
    }
    setInt(start, left);
    setInt(len, right - left);
    return line.mid(left, right - left);
}

void TokenIndex::build(const QString& text)
{
    m_map.clear();
    m_total = 0;
    m_valid = false;
    const int n = text.size();
    int line = 0;
    int lineStart = 0;
    int i = 0;
    while (i < n) {
        const QChar ch = text.at(i);
        if (ch == QLatin1Char('\n')) {
            ++line;
            lineStart = i + 1;
            ++i;
            continue;
        }
        if (!isTokenChar(ch)) {
            ++i;
            continue;
        }
        const int start = i;
        while (i < n && isTokenChar(text.at(i))) {
            ++i;
        }
        const int len = i - start;
        if (len < kMinTokenLen) {
            continue;
        }
        const QString token = text.mid(start, len);
        auto it = m_map.find(token);
        if (it == m_map.end()) {
            it = m_map.insert(token, QVector<TokenOccurrence>());
        }
        it.value().append({ line, start - lineStart, len });
        ++m_total;
    }
    m_valid = true;
}

QVector<TokenOccurrence> TokenIndex::occurrences(const QString& token) const
{
    return m_map.value(token);
}
