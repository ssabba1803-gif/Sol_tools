#include "core/RtlAlignInternal.h"

#include "core/RtlAlignParse.h"

namespace {

// Scans a balanced "( ... )" group starting at the first '(' of rest.
bool takeBalanced(QString* rest, QString* group) {
    const int open = rest->indexOf(QLatin1Char('('));
    if (open < 0) {
        return false;
    }
    int depth = 0;
    for (int i = open; i < rest->size(); ++i) {
        const QChar c = rest->at(i);
        depth += (c == QLatin1Char('(')) ? 1 : 0;
        depth -= (c == QLatin1Char(')')) ? 1 : 0;
        const bool closed = depth == 0;
        if (closed) {
            *group = rest->left(i + 1).trimmed();
            *rest = rest->mid(i + 1).trimmed();
            return true;
        }
    }
    return false;
}

// Optional "#(...)" parameter override before the instance name.
bool takeParam(QString* rest, QString* param) {
    if (!rest->startsWith(QLatin1Char('#'))) {
        return true;
    }
    return takeBalanced(rest, param);
}

QString fieldAt(const RtlLine& l, int idx) {
    return idx < l.fields.size() ? l.fields.at(idx) : QString();
}

}  // namespace

QString rtlFixedIndent() {
    return QStringLiteral("     ");
}

bool rtlIsReservedWord(const QString& w) {
    static const char* const words[] = {
        "module", "endmodule", "function", "endfunction", "task",
        "endtask", "if", "else", "case", "endcase", "for", "while",
        "always", "always_ff", "always_comb", "always_latch", "initial",
        "assign", "wire", "reg", "logic", "bit", "byte", "int",
        "integer", "input", "output", "inout", "parameter",
        "localparam", "generate", "endgenerate", "begin", "end",
        "interface", "endinterface", "package", "endpackage", "class",
        "endclass", "typedef", "enum", "struct", "return", "posedge",
        "negedge", "or", "and", "not", "defparam", "specify",
        "endspecify", "primitive", "endprimitive",
    };
    for (const char* t : words) {
        if (w == QLatin1String(t)) {
            return true;
        }
    }
    return false;
}

void alignInstance(QVector<RtlLine>& lines, int from, int to) {
    for (int i = from; i < to; ++i) {
        RtlLine& l = lines[i];
        QString out = rtlFixedIndent() + fieldAt(l, 0);
        if (!fieldAt(l, 1).isEmpty()) {
            out += QStringLiteral(" ") + fieldAt(l, 1);
        }
        out += QStringLiteral(" ") + fieldAt(l, 2) + QStringLiteral(" (");
        l.code = out;
        l.structured = true;
    }
}

// Instance header: "<module> [#(...)] <inst> (" e.g. "sub u_sub (".
// fields = { module, param group (may be empty), instance name }.
bool rtlParseInstance(const QString& body, QStringList* f) {
    if (!body.endsWith(QLatin1Char('('))) {
        return false;
    }
    int end = 0;
    const QString type = rtlReadWord(body, 0, &end);
    if (type.isEmpty() || rtlIsReservedWord(type)) {
        return false;
    }
    QString rest = body.mid(end).trimmed();
    QString param;
    if (!takeParam(&rest, &param)) {
        return false;
    }
    int nameEnd = 0;
    const QString name = rtlReadWord(rest, 0, &nameEnd);
    if (name.isEmpty()) {
        return false;
    }
    const QString tail = rest.mid(nameEnd).trimmed();
    if (tail != QLatin1String("(")) {
        return false;
    }
    *f = { type, param, name };
    return true;
}
