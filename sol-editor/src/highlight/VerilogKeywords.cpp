#include "VerilogHighlighterInternal.h"

namespace {
const char* const kKeywords[] = {
    "always", "always_comb", "always_ff", "always_latch", "and",
    "assert", "assign", "automatic", "begin", "break",
    "buf", "case", "casex", "casez", "class",
    "const", "continue", "deassign", "default", "disable",
    "do", "else", "end", "endcase", "endclass",
    "endfunction", "endgenerate", "endinterface", "endmodule", "endpackage",
    "endproperty", "endsequence", "endtask", "enum", "export",
    "final", "for", "force", "forever", "fork",
    "function", "generate", "if", "iff", "import",
    "initial", "inside", "interface", "join", "join_any",
    "join_none", "macromodule", "modport", "module", "nand",
    "negedge", "nor", "not", "or", "package",
    "posedge", "priority", "property", "release", "repeat",
    "return", "sequence", "static", "struct", "task",
    "typedef", "union", "unique", "virtual", "wait",
    "while", "xnor", "xor",
};

const char* const kTypes[] = {
    "bit", "byte", "chandle", "event", "genvar",
    "inout", "input", "int", "integer", "localparam",
    "logic", "longint", "output", "parameter", "real",
    "realtime", "ref", "reg", "shortint", "shortreal",
    "signed", "string", "time", "unsigned", "void",
    "wire",
};

int cmpAscii(const QStringView& w, const char* s)
{
    const int n = int(w.size());
    for (int i = 0; i < n; ++i) {
        if (s[i] == 0) {
            return 1;
        }
        const ushort wc = w.at(i).unicode();
        const uchar sc = static_cast<uchar>(s[i]);
        if (wc != sc) {
            return wc < sc ? -1 : 1;
        }
    }
    return s[n] == 0 ? 0 : -1;
}

bool containsSorted(const char* const* arr, size_t count,
                    const QStringView& w)
{
    size_t lo = 0;
    size_t hi = count;
    while (lo < hi) {
        const size_t mid = lo + (hi - lo) / 2;
        const int cmp = cmpAscii(w, arr[mid]);
        if (cmp == 0) {
            return true;
        }
        if (cmp < 0) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return false;
}
}  // namespace

bool verilogIsKeyword(const QStringView& w)
{
    return containsSorted(kKeywords, sizeof(kKeywords) / sizeof(*kKeywords),
                          w);
}

bool verilogIsType(const QStringView& w)
{
    return containsSorted(kTypes, sizeof(kTypes) / sizeof(*kTypes), w);
}
