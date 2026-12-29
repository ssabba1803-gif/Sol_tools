#include "HoverInfo.h"

#include "HoverInfoHelp.h"
#include "TokenIndex.h"

QString HoverTip::plainText() const
{
    QString out = title;
    for (const QString& l : lines) {
        out += QLatin1Char('\n') + l;
    }
    return out;
}

void HoverContext::ensureParams(const QString& text)
{
    if (paramsLoaded) {
        return;
    }
    params = VerilogDecl::collectParams(text);
    paramsLoaded = true;
}

void HoverContext::invalidate()
{
    params.clear();
    paramsLoaded = false;
}

HoverTip hoverAt(const QString& text, int line, int col, HoverContext* ctx)
{
    HoverTip tip;
    const QString lineText = HoverHelp::lineOf(text, line);
    if (lineText.isEmpty()) {
        return tip;
    }
    if (HoverHelp::rangeTip(lineText, col, &tip)) {
        return tip;
    }
    if (HoverHelp::literalTip(lineText, col, &tip)) {
        return tip;
    }
    const QHash<QString, QString> emptyModules;
    const QHash<QString, QString>& mods = ctx
        ? (ctx->modulesShared ? *ctx->modulesShared : ctx->modules)
        : emptyModules;
    if (HoverHelp::portTip(text, lineText, line, col, mods, &tip)) {
        return tip;
    }
    const int tokenCol = qBound(0, col, qMax(0, lineText.size() - 1));
    const QString token = TokenIndex::tokenAt(lineText, tokenCol);
    if (token.isEmpty()) {
        return tip;
    }
    HoverContext local;
    HoverContext* use = ctx ? ctx : &local;
    use->ensureParams(text);
    HoverHelp::paramTip(token, use->params, &tip);
    return tip;
}
