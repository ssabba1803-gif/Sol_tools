#pragma once

#include <QString>

enum class DocKind { Verilog, Makefile, Markdown, Plain };

DocKind detectKind(const QString& pathOrName);
QString kindLabel(DocKind kind);
QString fileDialogFilter();
