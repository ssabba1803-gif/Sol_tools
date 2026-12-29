#include "VerilogDeclParse.h"

#include "VerilogDeclNames.h"

namespace VerilogDeclParse {
void appendSym(QVector<SymbolDecl>* out, const VTok& tok, const QString& kind,
               int lineNo)
{
    SymbolDecl d;
    d.name = tok.text;
    d.kind = kind;
    d.line = lineNo;
    d.col = tok.col;
    d.len = tok.text.size();
    out->append(d);
}

namespace {
void collectModule(const QVector<VTok>& t, int lineNo,
                   QVector<SymbolDecl>* out)
{
    for (int i = 0; i < t.size(); ++i) {
        const bool kw = t.at(i).ident
            && t.at(i).text == QLatin1String("module")
            && VerilogDeclInternal::atStmtStart(t, i);
        if (!kw) {
            continue;
        }
        int j = i + 1;
        while (j < t.size() && (t.at(j).text == QLatin1String("automatic")
                                || t.at(j).text == QLatin1String("static"))) {
            ++j;
        }
        if (j >= t.size() || !t.at(j).ident) {
            continue;
        }
        appendSym(out, t.at(j), QStringLiteral("module"), lineNo);
    }
}

void collectDefine(const QString& clean, int lineNo,
                   QVector<SymbolDecl>* out)
{
    const int idx = clean.indexOf(QStringLiteral("`define"));
    if (idx < 0) {
        return;
    }
    int j = idx + 7;
    while (j < clean.size() && clean.at(j).isSpace()) {
        ++j;
    }
    const int st = j;
    while (j < clean.size() && VerilogDeclInternal::isIdChar(clean.at(j))) {
        ++j;
    }
    if (j == st) {
        return;
    }
    VTok tok;
    tok.text = clean.mid(st, j - st);
    tok.col = st;
    tok.ident = true;
    appendSym(out, tok, QStringLiteral("define"), lineNo);
}
}  // namespace

void collectLine(const QString& clean, int lineNo,
                 QVector<SymbolDecl>* out)
{
    const QVector<VTok> t = VerilogDeclInternal::lexLine(clean);
    collectModule(t, lineNo, out);
    collectDefine(clean, lineNo, out);
    for (int i = 0; i < t.size(); ++i) {
        const bool kw = t.at(i).ident
            && VerilogDeclInternal::atStmtStart(t, i);
        if (!kw) {
            continue;
        }
        const QString& s = t.at(i).text;
        const bool param = s == QLatin1String("parameter")
            || s == QLatin1String("localparam");
        if (param) {
            collectParamNames(t, i, s, lineNo, out);
            continue;
        }
        if (VerilogDeclInternal::isDeclKeyword(s)) {
            collectDeclNames(t, i, s, lineNo, out);
        }
    }
}
}  // namespace VerilogDeclParse
