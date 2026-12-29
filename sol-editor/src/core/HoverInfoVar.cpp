#include "HoverInfoHelp.h"
#include "ParamEval.h"

bool HoverHelp::paramTip(const QString& token,
                         const QHash<QString, ParamDef>& defs, HoverTip* tip)
{
    const auto it = defs.constFind(token);
    if (it == defs.constEnd()) {
        return false;
    }
    const ParamDef& def = it.value();
    QHash<QString, QString> exprs;
    for (auto d = defs.cbegin(); d != defs.cend(); ++d) {
        exprs.insert(d.key(), d.value().expr);
    }
    const QHash<QString, qint64> env = ParamEval::resolveAll(exprs);
    tip->valid = true;
    tip->title = token;
    tip->lines.clear();
    const auto v = env.constFind(token);
    const bool hasVal = v != env.constEnd();
    if (!hasVal) {
        tip->lines << QStringLiteral("= %1").arg(def.expr);
        tip->lines << def.kind;
        return true;
    }
    qint64 lit = 0;
    const bool isLit = ParamEval::parseNumber(def.expr, &lit)
        && lit == v.value();
    const QString rhs = ParamEval::decHex(v.value());
    tip->lines << (isLit ? QStringLiteral("= %1").arg(rhs)
                         : QStringLiteral("%1 = %2").arg(def.expr, rhs));
    tip->lines << def.kind;
    return true;
}
