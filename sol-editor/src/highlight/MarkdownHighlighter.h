#pragma once

#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>

// VS Code Dark+ style highlighter for Markdown.
class MarkdownHighlighter : public QSyntaxHighlighter {
public:
    explicit MarkdownHighlighter(QTextDocument* doc);

protected:
    void highlightBlock(const QString& text) override;

private:
    void highlightBlockLevel(const QString& text, const QString& trimmed);
    void highlightInline(const QString& text);
    void applyRe(const QString& text, const QRegularExpression& re,
                 const QTextCharFormat& fmt);

    QRegularExpression m_listRe;
    QRegularExpression m_codeRe;
    QRegularExpression m_boldRe;
    QRegularExpression m_italicRe;
    QRegularExpression m_linkRe;
    QRegularExpression m_strikeRe;
    QTextCharFormat m_heading;
    QTextCharFormat m_quote;
    QTextCharFormat m_marker;
    QTextCharFormat m_code;
    QTextCharFormat m_bold;
    QTextCharFormat m_italic;
    QTextCharFormat m_link;
    QTextCharFormat m_strike;
};
