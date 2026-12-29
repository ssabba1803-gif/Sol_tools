#pragma once

#include <QString>

namespace paths {

// mapping: "Z:\\ -> /home/sol/work/" (also "\\srv\share\ -> /mnt/s/")
// Returns an empty string when the path escapes through ".." or is unmapped.
QString mapToLinux(const QString& path, const QString& mapping);

bool looksWindowsPath(const QString& path);
// True when any path segment is ".." (either slash direction).
bool hasParentTraversal(const QString& path);
// Accepts user@host / host only; rejects option injection (-o...) and
// whitespace or control characters.
bool validSshHost(const QString& host);

}  // namespace paths
