#include "VerilogHighlighter.h"

VerilogHighlighter::VerilogHighlighter(QTextDocument* doc)
    : QSyntaxHighlighter(doc)
{
    m_kwFmt.setForeground(QColor(QStringLiteral("#569CD6")));
    m_typeFmt.setForeground(QColor(QStringLiteral("#4EC9B0")));
    m_numFmt.setForeground(QColor(QStringLiteral("#B5CEA8")));
    m_strFmt.setForeground(QColor(QStringLiteral("#CE9178")));
    m_cmtFmt.setForeground(QColor(QStringLiteral("#636775")));
    m_preFmt.setForeground(QColor(QStringLiteral("#C586C0")));
    m_sysFmt.setForeground(QColor(QStringLiteral("#DCDCAA")));
    m_paramFmt.setForeground(QColor(QStringLiteral("#9CDCFE")));
}
