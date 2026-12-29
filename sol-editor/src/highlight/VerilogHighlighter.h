#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>

// VS Code Dark+ style highlighter for Verilog / SystemVerilog.
class VerilogHighlighter : public QSyntaxHighlighter {
public:
    explicit VerilogHighlighter(QTextDocument* doc);

protected:
    void highlightBlock(const QString& text) override;

private:
    int consumeBlockComment(const QString& text, int start);
    bool tryNumber(const QString& text, int i, int* len);
    int scanString(const QString& text, int start);
    int scanPreproc(const QString& text, int start);
    void applyIdent(const QString& text, int start, int end);

    QTextCharFormat m_kwFmt;
    QTextCharFormat m_typeFmt;
    QTextCharFormat m_numFmt;
    QTextCharFormat m_strFmt;
    QTextCharFormat m_cmtFmt;
    QTextCharFormat m_preFmt;
    QTextCharFormat m_sysFmt;
    QTextCharFormat m_paramFmt;
};
