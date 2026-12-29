#include "VerilogDecl.h"

#include "VerilogDeclParamParse.h"
#include "VerilogDeclPortParse.h"

using VerilogDeclInternal::VTok;
using namespace VerilogDeclDetail;

namespace {
bool hasModuleDecl(const QVector<VTok>& t, const QString& name)
{
    for (int i = 0; i < t.size(); ++i) {
        const bool kw = t.at(i).ident && t.at(i).text == "module";
        if (!kw) {
            continue;
        }
        int j = i + 1;
        while (j < t.size() && (t.at(j).text == "automatic"
                                || t.at(j).text == "static")) {
            ++j;
        }
        if (j < t.size() && t.at(j).text == name) {
            return true;
        }
    }
    return false;
}

bool hasAnyModuleDecl(const QVector<VTok>& t)
{
    for (const VTok& tok : t) {
        if (tok.ident && tok.text == QLatin1String("module")) {
            return true;
        }
    }
    return false;
}

bool hasEndmodule(const QVector<VTok>& t)
{
    for (const VTok& tok : t) {
        if (tok.ident && tok.text == QLatin1String("endmodule")) {
            return true;
        }
    }
    return false;
}
}  // namespace

QVector<PortDecl> VerilogDecl::collectPorts(const QString& text,
                                            const QString& moduleName)
{
    QVector<PortDecl> out;
    bool inBlock = false;
    bool inside = false;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (int ln = 0; ln < lines.size(); ++ln) {
        const QString clean = stripLine(lines.at(ln), &inBlock);
        if (clean.trimmed().isEmpty()) {
            continue;
        }
        const QVector<VTok> t = VerilogDeclInternal::lexLine(clean);
        const bool modStart = hasModuleDecl(t, moduleName);
        if (!inside && modStart) {
            inside = true;
        }
        if (!inside) {
            continue;
        }
        const bool anyMod = hasAnyModuleDecl(t);
        if (!modStart && anyMod) {
            break;
        }
        VerilogDeclPortParse::parsePorts(t, clean, &out);
        if (hasEndmodule(t)) {
            break;
        }
    }
    return out;
}

QHash<QString, ParamDef> VerilogDecl::collectParams(const QString& text)
{
    QHash<QString, ParamDef> out;
    bool inBlock = false;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (int ln = 0; ln < lines.size(); ++ln) {
        const QString clean = stripLine(lines.at(ln), &inBlock);
        if (clean.trimmed().isEmpty()) {
            continue;
        }
        addDefineParam(clean, ln, &out);
        const QVector<VTok> t = VerilogDeclInternal::lexLine(clean);
        for (int i = 0; i < t.size(); ++i) {
            const bool kw = t.at(i).ident
                && VerilogDeclInternal::atStmtStart(t, i);
            if (!kw) {
                continue;
            }
            const bool isParam = t.at(i).text == "parameter"
                || t.at(i).text == "localparam";
            if (isParam) {
                collectParamDefs(t, i, t.at(i).text, clean, ln, &out);
            }
        }
    }
    return out;
}
