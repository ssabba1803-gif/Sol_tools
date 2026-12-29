#pragma once

#include <QHash>

#include "VerilogDecl.h"
#include "VerilogDeclInternal.h"

namespace VerilogDeclDetail {
void addDefineParam(const QString& clean, int lineNo,
                    QHash<QString, ParamDef>* out);
void collectParamDefs(const QVector<VerilogDeclInternal::VTok>& t, int kw,
                      const QString& kind, const QString& clean, int lineNo,
                      QHash<QString, ParamDef>* out);
}  // namespace VerilogDeclDetail
