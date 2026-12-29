#include "VerilogDecl.h"

#include "VerilogDeclInternal.h"

using VerilogDeclInternal::VTok;

namespace VerilogDeclDetail {
void addDefineParam(const QString& clean, int lineNo,
                    QHash<QString, ParamDef>* out)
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
    const bool macroFn = j < clean.size()
        && clean.at(j) == QLatin1Char('(');
    if (macroFn) {
        return;
    }
    const QString name = clean.mid(st, j - st);
    const QString expr = clean.mid(j).trimmed();
    if (expr.isEmpty() || out->contains(name)) {
        return;
    }
    ParamDef d;
    d.expr = expr;
    d.kind = QStringLiteral("`define");
    d.line = lineNo;
    out->insert(name, d);
}

void collectParamDefs(const QVector<VTok>& t, int kw, const QString& kind,
                      const QString& clean, int lineNo,
                      QHash<QString, ParamDef>* out)
{
    int depth = 0;
    int j = kw + 1;
    while (j < t.size()) {
        const QString& s = t.at(j).text;
        const bool opener = s == QLatin1String("(") || s == QLatin1String("[")
            || s == QLatin1String("{");
        const bool closer = s == QLatin1String(")") || s == QLatin1String("]")
            || s == QLatin1String("}");
        if (closer && depth == 0) {
            break;
        }
        if (opener) {
            ++depth;
            ++j;
            continue;
        }
        if (closer) {
            --depth;
            ++j;
            continue;
        }
        if (s == QLatin1String(";")) {
            break;
        }
        const bool isName = depth == 0 && t.at(j).ident
            && j + 1 < t.size() && t.at(j + 1).text == "="
            && (j + 2 >= t.size() || t.at(j + 2).text != "=");
        if (!isName) {
            ++j;
            continue;
        }
        int k = j + 2;
        int d2 = 0;
        while (k < t.size()) {
            const QString& e = t.at(k).text;
            const bool o2 = e == QLatin1String("(") || e == QLatin1String("[")
                || e == QLatin1String("{");
            const bool c2 = e == QLatin1String(")") || e == QLatin1String("]")
                || e == QLatin1String("}");
            if (c2 && d2 == 0) {
                break;
            }
            if (o2) {
                ++d2;
                ++k;
                continue;
            }
            if (c2) {
                --d2;
                ++k;
                continue;
            }
            const bool sep = d2 == 0 && (e == QLatin1String(",")
                                         || e == QLatin1String(";"));
            if (sep) {
                break;
            }
            ++k;
        }
        const int exprStart = t.at(j + 1).col + 1;
        const int exprEnd = k < t.size() ? t.at(k).col : clean.size();
        const QString expr =
            clean.mid(exprStart, exprEnd - exprStart).trimmed();
        const QString name = t.at(j).text;
        if (!expr.isEmpty() && !out->contains(name)) {
            ParamDef d;
            d.expr = expr;
            d.kind = kind;
            d.line = lineNo;
            out->insert(name, d);
        }
        const bool hitSemi = k < t.size() && t.at(k).text == ";";
        if (hitSemi) {
            break;
        }
        j = (k > j) ? k : j + 1;
    }
}
}  // namespace VerilogDeclDetail
