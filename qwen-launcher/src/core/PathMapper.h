#pragma once

#include <QString>

namespace paths {

// mapping: "Z:\\ -> /home/sol/work/" (also "\\\\srv\\share\\ -> /mnt/s/")
QString mapToLinux(const QString& path, const QString& mapping);

bool looksWindowsPath(const QString& path);

}  // namespace paths
