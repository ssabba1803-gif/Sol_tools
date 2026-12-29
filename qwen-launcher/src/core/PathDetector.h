#pragma once

#include <QString>
#include <QStringList>

namespace paths {

QStringList findFolderPaths(const QString& text);
QString trimCandidate(QString s);

}  // namespace paths
