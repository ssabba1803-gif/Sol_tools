#include "VerilogHighlighter.h"

namespace {
bool isIdentStart(QChar c)
{
    return c.isLetter() || c == QLatin1Char('_') || c == QLatin1Char('$');
}

bool isIdentChar(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_')
        || c == QLatin1Char('$');
}
}  // namespace

// Formats a /* ... */ comment starting at `start`. Returns the index after
// "*\/", or -1 when the comment continues on the next line (state 1).
int VerilogHighlighter::consumeBlockComment(const QString& text, int start)
{
    const int n = text.size();
    const int end = text.indexOf(QLatin1String("*/"), start + 2);
    if (end < 0) {
        setFormat(start, n - start, m_cmtFmt);
        return -1;
    }
    setFormat(start, end + 2 - start, m_cmtFmt);
    return end + 2;
}

void VerilogHighlighter::highlightBlock(const QString& text)
{
    int i = 0;
    const int n = text.size();
    const bool inComment = previousBlockState() == 1;
    if (inComment) {
        i = consumeBlockComment(text, 0);
    }
    if (inComment && i < 0) {
        setCurrentBlockState(1);
        return;
    }
    setCurrentBlockState(0);
    while (i < n) {
        const QChar c = text.at(i);
        const bool hasNext = i + 1 < n;
        if (c == '/' && hasNext && text.at(i + 1) == '/') {
            setFormat(i, n - i, m_cmtFmt);
            return;
        }
        const bool blockStart =
            c == '/' && hasNext && text.at(i + 1) == '*';
        const int blockNext =
            blockStart ? consumeBlockComment(text, i) : -2;
        if (blockNext == -1) {
            setCurrentBlockState(1);
            return;
        }
        if (blockNext >= 0) {
            i = blockNext;
            continue;
        }
        if (c == '"') {
            i = scanString(text, i);
            continue;
        }
        if (c == '`') {
            i = scanPreproc(text, i);
            continue;
        }
        const bool numberStart = c.isDigit() || c == QLatin1Char('\'');
        int numLen = 0;
        if (numberStart && tryNumber(text, i, &numLen)) {
            i += numLen;
            continue;
        }
        if (isIdentStart(c)) {
            int j = i + 1;
            while (j < n && isIdentChar(text.at(j))) {
                ++j;
            }
            applyIdent(text, i, j);
            i = j;
            continue;
        }
        ++i;
    }
}
