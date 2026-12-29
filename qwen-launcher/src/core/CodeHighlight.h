#pragma once

#include <QString>

namespace md {

// Syntax-colored HTML fragment (not wrapped in <pre>).
QString highlightCode(const QString& code, const QString& lang);

}  // namespace md
