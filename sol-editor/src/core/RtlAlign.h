#pragma once

#include <QString>

// Aligns Verilog port/wire/reg/logic declarations, instance port
// connections, assign statements and trailing // comments on complete lines.
// Only whitespace outside strings/comments is changed.
QString alignRtlText(const QString& text);
