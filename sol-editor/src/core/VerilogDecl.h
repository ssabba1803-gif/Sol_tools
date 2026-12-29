#pragma once

#include <QHash>
#include <QString>
#include <QVector>

struct DeclPos {
    int line = -1;
    int col = 0;
    int len = 0;
    bool ok() const { return line >= 0; }
};

struct SymbolDecl {
    QString name;
    QString kind;
    int line = 0;
    int col = 0;
    int len = 0;
};

struct ParamDef {
    QString expr;
    QString kind;
    int line = 0;
};

struct PortDecl {
    QString direction;
    QString net;
    QString range;
    QString name;
};

// Lightweight Verilog declaration scanner (no full parser).
namespace VerilogDecl {
QString stripLine(const QString& raw, bool* inBlock);
QVector<SymbolDecl> collect(const QString& text);
DeclPos findDefinition(const QString& text, const QString& token);
DeclPos findModuleDefinition(const QString& text, const QString& moduleName);
QHash<QString, ParamDef> collectParams(const QString& text);
QVector<PortDecl> collectPorts(const QString& text, const QString& moduleName);
}  // namespace VerilogDecl
