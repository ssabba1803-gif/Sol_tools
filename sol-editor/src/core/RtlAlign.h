#pragma once

#include <QString>

// Aligns Verilog port/wire/reg/logic declarations, instance headers and port
// connections, assign statements and trailing // comments on complete lines.
// input/output/inout declarations and instance headers get a fixed 5-space
// indent, tabs become four spaces, and only whitespace outside strings and
// block comments is changed. Running it again is idempotent.
QString alignRtlText(const QString& text);

// Expands tabs outside string literals to four spaces.
QString expandRtlTabs(const QString& text);
