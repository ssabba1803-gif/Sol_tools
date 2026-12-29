#pragma once

#include <QHash>
#include <QString>
#include <memory>

#include "CancelFlag.h"
#include "VerilogDecl.h"

// Folder-wide symbol index for F12 jump and hover port lookup.
struct IndexedDef {
    QString path;
    int line = -1;
    int col = 0;
    int len = 0;
    bool ok() const { return !path.isEmpty() && line >= 0; }
};

struct ProjectIndex {
    QHash<QString, IndexedDef> defs;      // token -> first definition
    QHash<QString, QString> moduleTexts;  // module name -> source text
    int files = 0;
    bool limited = false;
};

std::shared_ptr<ProjectIndex> scanProject(const QString& root,
                                          const CancelFlag& cancel);
