#include "MakefileHighlighter.h"

#include <QRegularExpression>

MakefileHighlighter::MakefileHighlighter(QTextDocument* doc)
    : QSyntaxHighlighter(doc)
{
    m_comment.setForeground(QColor(QStringLiteral("#636775")));
    m_keyword.setForeground(QColor(QStringLiteral("#569CD6")));
    m_var.setForeground(QColor(QStringLiteral("#9CDCFE")));
    m_target.setForeground(QColor(QStringLiteral("#DCDCAA")));
    m_command.setForeground(QColor(QStringLiteral("#4EC9B0")));
}

void MakefileHighlighter::highlightBlock(const QString& text)
{
    const int n = text.size();
    if (n == 0) {
        return;
    }
    const QString trimmed = text.trimmed();
    if (trimmed.startsWith(QLatin1Char('#'))) {
        setFormat(0, n, m_comment);
        return;
    }
    const int hash = findComment(text);
    const int codeEnd = hash < 0 ? n : hash;
    if (hash >= 0) {
        setFormat(hash, n - hash, m_comment);
    }
    if (codeEnd <= 0) {
        return;
    }
    const bool recipe = text.startsWith(QLatin1Char('\t'));
    if (!recipe && highlightDirective(text, codeEnd)) {
        highlightVars(text, codeEnd);
        return;
    }
    if (!recipe && highlightAssignment(text)) {
        highlightVars(text, codeEnd);
        return;
    }
    if (!recipe) {
        highlightTarget(text);
    }
    if (recipe) {
        highlightRecipe(text, codeEnd);
    }
    highlightVars(text, codeEnd);
}

int MakefileHighlighter::findComment(const QString& text) const
{
    const int n = text.size();
    for (int i = 0; i < n; ++i) {
        if (text.at(i) == QLatin1Char('\\')) {
            ++i;
            continue;
        }
        if (text.at(i) == QLatin1Char('#')) {
            return i;
        }
    }
    return -1;
}

void MakefileHighlighter::highlightVars(const QString& text, int codeEnd)
{
    static const QRegularExpression varRe(QStringLiteral(
        "\\$\\$|\\$[({][^)}\\n]*[)}]|\\$[@<^?*+%]"));
    auto it = varRe.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const int start = m.capturedStart();
        if (start >= codeEnd) {
            break;
        }
        setFormat(start, qMin(m.capturedLength(), codeEnd - start), m_var);
    }
}

bool MakefileHighlighter::highlightDirective(const QString& text,
                                             int codeEnd)
{
    static const QRegularExpression dirRe(QStringLiteral(
        "^\\s*(ifeq|ifneq|ifdef|ifndef|else|endif|include|-include|"
        "sinclude|define|endef|export|unexport|override|vpath)\\b"));
    const QRegularExpressionMatch m = dirRe.match(text.left(codeEnd));
    if (!m.hasMatch()) {
        return false;
    }
    setFormat(m.capturedStart(1), m.capturedLength(1), m_keyword);
    return true;
}

bool MakefileHighlighter::highlightAssignment(const QString& text)
{
    static const QRegularExpression assignRe(QStringLiteral(
        "^\\s*([A-Za-z_][A-Za-z0-9_.\\-]*)\\s*(:=|::=|\\+=|\\?=|!=|=)"));
    const QRegularExpressionMatch m = assignRe.match(text);
    if (!m.hasMatch()) {
        return false;
    }
    setFormat(m.capturedStart(1), m.capturedLength(1), m_var);
    setFormat(m.capturedStart(2), m.capturedLength(2), m_keyword);
    return true;
}

void MakefileHighlighter::highlightTarget(const QString& text)
{
    static const QRegularExpression targetRe(QStringLiteral(
        "^([^\\s:=#][^:=#]*?)\\s*:(?!=)"));
    const QRegularExpressionMatch m = targetRe.match(text);
    if (!m.hasMatch()) {
        return;
    }
    setFormat(m.capturedStart(1), m.capturedLength(1), m_target);
}

void MakefileHighlighter::highlightRecipe(const QString& text, int codeEnd)
{
    int i = 1;
    while (i < codeEnd) {
        const QChar c = text.at(i);
        if (c != QLatin1Char('@') && c != QLatin1Char('-')
            && c != QLatin1Char('+')) {
            break;
        }
        ++i;
    }
    int j = i;
    while (j < codeEnd && !text.at(j).isSpace()) {
        ++j;
    }
    if (j > i) {
        setFormat(i, j - i, m_command);
    }
}
