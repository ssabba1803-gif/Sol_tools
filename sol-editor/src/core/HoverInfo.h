#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <memory>

#include "VerilogDecl.h"

// Hover mini-tip result: title + detail lines.
struct HoverTip {
    bool valid = false;
    QString title;
    QStringList lines;
    QString plainText() const;
};

// Per-editor hover cache: parameter definitions of the current document and
// module source texts (module name -> source) for instance-port lookup.
struct HoverContext {
    QHash<QString, QString> modules;
    std::shared_ptr<const QHash<QString, QString>> modulesShared;
    QHash<QString, ParamDef> params;
    bool paramsLoaded = false;
    void ensureParams(const QString& text);
    void invalidate();
};

// Computes the hover tip at (line, col) of the document text.
// ctx is optional (nullptr computes parameters on the fly).
HoverTip hoverAt(const QString& text, int line, int col, HoverContext* ctx);
