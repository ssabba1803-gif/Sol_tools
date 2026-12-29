#include "MarkdownHighlighter.h"

namespace {
int headingLevel(const QString& trimmed)
{
    if (!trimmed.startsWith(QLatin1Char('#'))) {
        return 0;
    }
    int k = 0;
    while (k < trimmed.size() && k < 7 && trimmed.at(k) == '#') {
        ++k;
    }
    const bool spaceAfter =
        k == trimmed.size() || trimmed.at(k) == QLatin1Char(' ');
    return (k >= 1 && k <= 6 && spaceAfter) ? k : 0;
}
}  // namespace

MarkdownHighlighter::MarkdownHighlighter(QTextDocument* doc)
    : QSyntaxHighlighter(doc)
{
    m_listRe.setPattern(QStringLiteral("^(\\s*)([-*+]|\\d+\\.)(\\s+)"));
    m_codeRe.setPattern(QStringLiteral("`[^`\\n]+`"));
    m_boldRe.setPattern(
        QStringLiteral("(?:\\*\\*|__)(?=\\S)(.+?)(?<=\\S)(?:\\*\\*|__)"));
    m_italicRe.setPattern(QStringLiteral(
        "(?<![\\*_])(?:\\*|_)(?=\\S)(.+?)(?<=\\S)(?:\\*|_)(?![\\*_])"));
    m_linkRe.setPattern(
        QStringLiteral("\\[([^\\]\\n]+)\\]\\(([^)\\n]+)\\)"));
    m_strikeRe.setPattern(QStringLiteral("~~(.+?)~~"));

    m_heading.setForeground(QColor(QStringLiteral("#569CD6")));
    m_heading.setFontWeight(QFont::Bold);
    m_quote.setForeground(QColor(QStringLiteral("#636775")));
    m_quote.setFontItalic(true);
    m_marker.setForeground(QColor(QStringLiteral("#6796E6")));
    m_code.setForeground(QColor(QStringLiteral("#CE9178")));
    m_bold.setForeground(QColor(QStringLiteral("#E8E8F0")));
    m_bold.setFontWeight(QFont::Bold);
    m_italic.setForeground(QColor(QStringLiteral("#C9C9D1")));
    m_italic.setFontItalic(true);
    m_link.setForeground(QColor(QStringLiteral("#4EC9B0")));
    m_link.setFontUnderline(true);
    m_strike.setForeground(QColor(QStringLiteral("#858585")));
    m_strike.setFontStrikeOut(true);
}

void MarkdownHighlighter::highlightBlock(const QString& text)
{
    const int prev = previousBlockState();
    const QString trimmed = text.trimmed();
    const bool isFence = trimmed.startsWith(QLatin1String("```"))
        || trimmed.startsWith(QLatin1String("~~~"));
    if (isFence) {
        setFormat(0, text.size(), m_code);
        setCurrentBlockState(prev == 1 ? 0 : 1);
        return;
    }
    if (prev == 1) {
        setFormat(0, text.size(), m_code);
        setCurrentBlockState(1);
        return;
    }
    setCurrentBlockState(0);
    highlightBlockLevel(text, trimmed);
    highlightInline(text);
}

void MarkdownHighlighter::highlightBlockLevel(const QString& text,
                                              const QString& trimmed)
{
    if (trimmed.isEmpty()) {
        return;
    }
    if (headingLevel(trimmed) > 0) {
        setFormat(0, text.size(), m_heading);
        return;
    }
    if (trimmed.startsWith(QLatin1Char('>'))) {
        setFormat(0, text.size(), m_quote);
        return;
    }
    const QRegularExpressionMatch m = m_listRe.match(text);
    if (m.hasMatch()) {
        setFormat(m.capturedStart(2), m.capturedLength(2), m_marker);
    }
}

void MarkdownHighlighter::highlightInline(const QString& text)
{
    applyRe(text, m_linkRe, m_link);
    applyRe(text, m_italicRe, m_italic);
    applyRe(text, m_strikeRe, m_strike);
    applyRe(text, m_boldRe, m_bold);
    applyRe(text, m_codeRe, m_code);
}

void MarkdownHighlighter::applyRe(const QString& text,
                                  const QRegularExpression& re,
                                  const QTextCharFormat& fmt)
{
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        setFormat(m.capturedStart(), m.capturedLength(), fmt);
    }
}
