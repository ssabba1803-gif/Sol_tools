#pragma once

#include <QString>

namespace md {

// Minimal inline markdown -> rich text HTML (inline `code`, **bold**).
QString inlineHtml(const QString& text);

}  // namespace md
