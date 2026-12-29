#include "VerilogDeclNames.h"

namespace VerilogDeclParse {
namespace {
bool isOpen(const QString& s)
{
    return s == QLatin1String("(") || s == QLatin1String("[")
        || s == QLatin1String("{");
}

bool isClose(const QString& s)
{
    return s == QLatin1String(")") || s == QLatin1String("]")
        || s == QLatin1String("}");
}
}  // namespace

void collectParamNames(const QVector<VTok>& t, int kw, const QString& kind,
                       int lineNo, QVector<SymbolDecl>* out)
{
    int depth = 0;
    for (int j = kw + 1; j < t.size(); ++j) {
        const QString& s = t.at(j).text;
        if (s == QLatin1String(";")) {
            break;
        }
        if (isOpen(s)) {
            ++depth;
            continue;
        }
        if (isClose(s)) {
            --depth;
            continue;
        }
        const bool eqNext = j + 1 < t.size() && t.at(j + 1).text == "="
            && (j + 2 >= t.size() || t.at(j + 2).text != "=");
        const bool prevNotEq = j == kw + 1 || t.at(j - 1).text != "=";
        const bool isName = depth == 0 && t.at(j).ident && eqNext
            && prevNotEq;
        if (!isName) {
            continue;
        }
        appendSym(out, t.at(j), kind, lineNo);
    }
}

void collectDeclNames(const QVector<VTok>& t, int kw, const QString& kind,
                      int lineNo, QVector<SymbolDecl>* out)
{
    int depth = 0;
    for (int j = kw + 1; j < t.size(); ++j) {
        const QString& s = t.at(j).text;
        const bool stop = s == QLatin1String(";") || s == QLatin1String("=");
        if (stop) {
            break;
        }
        if (isOpen(s)) {
            ++depth;
            continue;
        }
        if (isClose(s) && depth == 0) {
            break;
        }
        if (isClose(s)) {
            --depth;
            continue;
        }
        const bool name = depth == 0 && t.at(j).ident
            && !VerilogDeclInternal::isTypeWord(s);
        if (name) {
            appendSym(out, t.at(j), kind, lineNo);
        }
    }
}
}  // namespace VerilogDeclParse
