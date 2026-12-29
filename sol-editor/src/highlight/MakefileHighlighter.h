#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>

// VS Code Dark+ style highlighter for Makefiles.
class MakefileHighlighter : public QSyntaxHighlighter {
public:
    explicit MakefileHighlighter(QTextDocument* doc);

protected:
    void highlightBlock(const QString& text) override;

private:
    int findComment(const QString& text) const;
    void highlightVars(const QString& text, int codeEnd);
    bool highlightDirective(const QString& text, int codeEnd);
    bool highlightAssignment(const QString& text);
    void highlightTarget(const QString& text);
    void highlightRecipe(const QString& text, int codeEnd);

    QTextCharFormat m_comment;
    QTextCharFormat m_keyword;
    QTextCharFormat m_var;
    QTextCharFormat m_target;
    QTextCharFormat m_command;
};
