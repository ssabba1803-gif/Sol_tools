#pragma once

#include <QString>

enum class AttachKind { Image, Text, Document, Other };

AttachKind attachKind(const QString& name, const QString& mime);
QString attachKindLabel(AttachKind kind);
// Reads at most maxBytes and decodes UTF-8, falling back to CP949/EUC-KR.
QString readTextHead(const QString& absPath, int maxBytes = 65536,
                     bool* truncated = nullptr);
