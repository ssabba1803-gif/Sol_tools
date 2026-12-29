#pragma once

#include "VerilogDeclParse.h"

// Internal: declared identifier lists after a keyword token.
namespace VerilogDeclParse {
void collectParamNames(const QVector<VTok>& t, int kw, const QString& kind,
                       int lineNo, QVector<SymbolDecl>* out);
void collectDeclNames(const QVector<VTok>& t, int kw, const QString& kind,
                      int lineNo, QVector<SymbolDecl>* out);
}  // namespace VerilogDeclParse
