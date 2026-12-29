#pragma once

#include "VerilogDecl.h"
#include "VerilogDeclInternal.h"

namespace VerilogDeclPortParse {
using VTok = VerilogDeclInternal::VTok;

void parsePorts(const QVector<VTok>& t, const QString& clean,
                QVector<PortDecl>* out);
}  // namespace VerilogDeclPortParse
