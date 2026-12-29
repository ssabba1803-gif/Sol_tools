#pragma once

#include <QString>
#include <cstdio>

namespace perf {

constexpr int kLines = 10000;

inline QString makeVerilog(int lines)
{
    static const char* const pattern[] = {
        "    // pipeline stage keep formatting realistic for highlight\n",
        "    always_ff @(posedge clk or negedge rst_n) begin\n",
        "        if (!rst_n) data_q <= 32'h0000_0000;\n",
        "        else data_q <= data_q + 32'd1; // increment\n",
        "    end\n",
        "    assign valid = (data_q != 32'hFFFF_FFFF) && enable;\n",
        "    wire [7:0] checksum = data_q[7:0] ^ 8'hA5; /* mask */\n",
        "    `define STAGE_LIMIT 32'd64\n",
    };
    QString out;
    out.reserve(lines * 64);
    out += QStringLiteral(
        "module perf_top (input logic clk, input logic rst_n, input logic "
        "enable, output logic [31:0] data_q, output logic valid);\n");
    int i = 1;
    while (i < lines - 1) {
        out += QString::fromLatin1(pattern[i % 8]);
        ++i;
    }
    out += QStringLiteral("endmodule\n");
    return out;
}

inline void report(const char* name, qint64 ms,
                   const QString& extra = QString())
{
    std::printf("[PERF] %s_ms=%lld %s\n", name, static_cast<long long>(ms),
                extra.toUtf8().constData());
    std::fflush(stdout);
}
}  // namespace perf
