#pragma once

#include <QString>
#include <QSet>
#include <QVector>

// Shared tokenizer / keyword helpers for Verilog declaration parsing.
namespace VerilogDeclInternal {
struct VTok {
    QString text;
    int col = 0;
    bool ident = false;
};

inline bool isIdStart(QChar c)
{
    return c.isLetter() || c == QLatin1Char('_') || c == QLatin1Char('$');
}

inline bool isIdChar(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_')
        || c == QLatin1Char('$');
}

inline bool isTypeWord(const QString& s)
{
    static const QSet<QString> words = {
        QStringLiteral("wire"), QStringLiteral("reg"), QStringLiteral("logic"),
        QStringLiteral("tri"), QStringLiteral("uwire"), QStringLiteral("wand"),
        QStringLiteral("wor"), QStringLiteral("supply0"),
        QStringLiteral("supply1"), QStringLiteral("var"),
        QStringLiteral("signed"), QStringLiteral("unsigned"),
        QStringLiteral("bit"), QStringLiteral("byte"), QStringLiteral("int"),
        QStringLiteral("integer"), QStringLiteral("shortint"),
        QStringLiteral("longint"),
    };
    return words.contains(s);
}

inline bool isNetWord(const QString& s)
{
    static const QSet<QString> words = {
        QStringLiteral("wire"), QStringLiteral("reg"), QStringLiteral("logic"),
        QStringLiteral("tri"), QStringLiteral("uwire"), QStringLiteral("wand"),
        QStringLiteral("wor"), QStringLiteral("supply0"),
        QStringLiteral("supply1"), QStringLiteral("var"),
    };
    return words.contains(s);
}

inline bool isDeclKeyword(const QString& s)
{
    static const QSet<QString> words = {
        QStringLiteral("wire"), QStringLiteral("reg"), QStringLiteral("logic"),
        QStringLiteral("input"), QStringLiteral("output"),
        QStringLiteral("inout"), QStringLiteral("integer"),
        QStringLiteral("genvar"), QStringLiteral("tri"),
        QStringLiteral("bit"), QStringLiteral("byte"), QStringLiteral("int"),
        QStringLiteral("supply0"), QStringLiteral("supply1"),
        QStringLiteral("uwire"), QStringLiteral("wand"), QStringLiteral("wor"),
        QStringLiteral("var"),
    };
    return words.contains(s);
}

inline QVector<VTok> lexLine(const QString& s)
{
    QVector<VTok> out;
    int i = 0;
    const int n = s.size();
    while (i < n) {
        const QChar c = s.at(i);
        if (c.isSpace()) {
            ++i;
            continue;
        }
        if (isIdStart(c)) {
            const int st = i;
            while (i < n && isIdChar(s.at(i))) {
                ++i;
            }
            VTok t;
            t.text = s.mid(st, i - st);
            t.col = st;
            t.ident = true;
            out.append(t);
            continue;
        }
        if (c.isDigit()) {
            const int st = i;
            while (i < n && (s.at(i).isDigit() || s.at(i) == QLatin1Char('_')
                             || s.at(i) == QLatin1Char('\'')
                             || s.at(i).isLetter())) {
                ++i;
            }
            VTok t;
            t.text = s.mid(st, i - st);
            t.col = st;
            out.append(t);
            continue;
        }
        VTok t;
        t.text = QString(c);
        t.col = i;
        out.append(t);
        ++i;
    }
    return out;
}

inline bool atStmtStart(const QVector<VTok>& t, int i)
{
    if (i == 0) {
        return true;
    }
    const QString& p = t.at(i - 1).text;
    return p == QLatin1String(";") || p == QLatin1String("(")
        || p == QLatin1String(")") || p == QLatin1String(",");
}
}  // namespace VerilogDeclInternal
