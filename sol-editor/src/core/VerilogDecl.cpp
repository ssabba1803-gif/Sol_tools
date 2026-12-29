#include "VerilogDecl.h"

#include "VerilogDeclParse.h"

QString VerilogDecl::stripLine(const QString& raw, bool* inBlock)
{
    QString out;
    const int n = raw.size();
    int i = 0;
    while (i < n) {
        const int endBlock = *inBlock ? raw.indexOf(QStringLiteral("*/"), i)
                                      : -1;
        if (*inBlock && endBlock < 0) {
            return out;
        }
        if (*inBlock) {
            *inBlock = false;
            i = endBlock + 2;
            continue;
        }
        const QChar c = raw.at(i);
        if (c == QLatin1Char('"')) {
            const int e = raw.indexOf(QLatin1Char('"'), i + 1);
            i = (e < 0) ? n : e + 1;
            continue;
        }
        if (raw.mid(i, 2) == QLatin1String("//")) {
            break;
        }
        if (raw.mid(i, 2) == QLatin1String("/*")) {
            *inBlock = true;
            i += 2;
            continue;
        }
        out.append(c);
        ++i;
    }
    return out;
}

QVector<SymbolDecl> VerilogDecl::collect(const QString& text)
{
    QVector<SymbolDecl> out;
    bool inBlock = false;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size(); ++i) {
        const QString clean = stripLine(lines.at(i), &inBlock);
        if (clean.trimmed().isEmpty()) {
            continue;
        }
        VerilogDeclParse::collectLine(clean, i, &out);
    }
    return out;
}

DeclPos VerilogDecl::findDefinition(const QString& text, const QString& token)
{
    DeclPos pos;
    if (token.isEmpty()) {
        return pos;
    }
    bool inBlock = false;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size(); ++i) {
        const QString clean = stripLine(lines.at(i), &inBlock);
        if (!clean.contains(token)) {
            continue;
        }
        QVector<SymbolDecl> syms;
        VerilogDeclParse::collectLine(clean, i, &syms);
        for (const SymbolDecl& d : syms) {
            if (d.name != token) {
                continue;
            }
            pos.line = d.line;
            pos.col = d.col;
            pos.len = d.len;
            return pos;
        }
    }
    return pos;
}

DeclPos VerilogDecl::findModuleDefinition(const QString& text,
                                          const QString& moduleName)
{
    const QVector<SymbolDecl> syms = collect(text);
    for (const SymbolDecl& d : syms) {
        if (d.kind == QLatin1String("module") && d.name == moduleName) {
            DeclPos pos;
            pos.line = d.line;
            pos.col = d.col;
            pos.len = d.len;
            return pos;
        }
    }
    return DeclPos();
}
