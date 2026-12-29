#pragma once

#include <QSyntaxHighlighter>

#include "core/FileKinds.h"

// Creates the matching syntax highlighter (parented to doc via document).
// Returns nullptr for plain text documents.
QSyntaxHighlighter* createHighlighter(DocKind kind, QTextDocument* doc);
