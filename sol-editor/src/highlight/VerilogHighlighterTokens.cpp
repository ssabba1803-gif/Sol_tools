#include "VerilogHighlighter.h"

#include <QStringView>

#include "VerilogHighlighterInternal.h"

namespace {
bool isIdentChar(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_')
        || c == QLatin1Char('$');
}
}  // namespace

int VerilogHighlighter::scanString(const QString& text, int start)
{
    const int n = text.size();
    int i = start + 1;
    while (i < n) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('\\')) {
            i += 2;
            continue;
        }
        if (c == QLatin1Char('"')) {
            ++i;
            break;
        }
        ++i;
    }
    const int end = qMin(i, n);
    setFormat(start, end - start, m_strFmt);
    return end;
}

int VerilogHighlighter::scanPreproc(const QString& text, int start)
{
    const int n = text.size();
    int j = start + 1;
    while (j < n && isIdentChar(text.at(j))) {
        ++j;
    }
    setFormat(start, j - start, m_preFmt);
    const QString word = text.mid(start + 1, j - start - 1);
    const bool hasName = word == QLatin1String("define")
        || word == QLatin1String("undef") || word == QLatin1String("ifdef")
        || word == QLatin1String("ifndef") || word == QLatin1String("elsif");
    if (!hasName) {
        return j;
    }
    int k = j;
    while (k < n && text.at(k) == ' ') {
        ++k;
    }
    int e = k;
    while (e < n && isIdentChar(text.at(e))) {
        ++e;
    }
    if (e > k) {
        setFormat(k, e - k, m_paramFmt);
    }
    return e;
}

bool VerilogHighlighter::tryNumber(const QString& text, int i, int* len)
{
    const int n = scanVerilogNumber(text, i);
    if (n <= 0) {
        return false;
    }
    setFormat(i, n, m_numFmt);
    *len = n;
    return true;
}

void VerilogHighlighter::applyIdent(const QString& text, int start, int end)
{
    const QStringView tok = QStringView(text).mid(start, end - start);
    const int len = end - start;
    if (tok.at(0) == QLatin1Char('$')) {
        setFormat(start, len, m_sysFmt);
        return;
    }
    if (verilogIsKeyword(tok)) {
        setFormat(start, len, m_kwFmt);
        return;
    }
    if (verilogIsType(tok)) {
        setFormat(start, len, m_typeFmt);
        return;
    }
    int k = end;
    while (k < text.size() && text.at(k) == ' ') {
        ++k;
    }
    if (k < text.size() && text.at(k) == '(') {
        setFormat(start, len, m_sysFmt);
    }
}
