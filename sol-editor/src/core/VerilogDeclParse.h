#pragma once

#include <QString>
#include <QVector>

#include "VerilogDecl.h"
#include "VerilogDeclInternal.h"

// Internal: parse one comment-stripped Verilog line into symbols.
namespace VerilogDeclParse {
using VTok = VerilogDeclInternal::VTok;

void appendSym(QVector<SymbolDecl>* out, const VTok& tok, const QString& kind,
               int lineNo);
void collectLine(const QString& clean, int lineNo, QVector<SymbolDecl>* out);
}  // namespace VerilogDeclParse
