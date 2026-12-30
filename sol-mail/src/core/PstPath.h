#pragma once

#include <QString>

// PST path normalization shared by the Windows COM port and unit tests.
namespace pstpath {

// Trim quotes, unify slashes, strip \\?\ / \\.\ prefixes and clean.
QString normalizePstPath(const QString& raw);

// Case-insensitive comparison on the normalized path (plus canonical path
// when both exist, resolving short names and links).
bool samePstPath(const QString& a, const QString& b);

}  // namespace pstpath
