#pragma once

#include <QHash>
#include <QString>

#include "HoverInfo.h"

namespace HoverHelp {
QString lineOf(const QString& text, int lineNo);
bool rangeTip(const QString& lineText, int col, HoverTip* tip);
bool literalTip(const QString& lineText, int col, HoverTip* tip);
bool paramTip(const QString& token, const QHash<QString, ParamDef>& defs,
              HoverTip* tip);
bool portTip(const QString& text, const QString& lineText, int line, int col,
             const QHash<QString, QString>& modules, HoverTip* tip);
}  // namespace HoverHelp
