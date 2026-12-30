#include "core/RtlAlign.h"

#include <QString>

// Replaces tabs outside double-quoted Verilog string literals with four
// spaces (column width 4). String contents are preserved verbatim so a
// literal message never changes.
QString expandRtlTabs(const QString& text) {
    QString out;
    out.reserve(text.size() + 64);
    bool inStr = false;
    for (int i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('\t')) {
            out += inStr ? QStringLiteral("\t") : QStringLiteral("    ");
            continue;
        }
        if (inStr && c == QLatin1Char('\\') && i + 1 < text.size()) {
            out += c;
            out += text.at(++i);
            continue;
        }
        if (c == QLatin1Char('"')) {
            inStr = !inStr;
        }
        if (c == QLatin1Char('\n')) {
            inStr = false;
        }
        out += c;
    }
    return out;
}
