#pragma once

namespace smokev12 {

inline const char* kTopV1 =
    "module top_wrap (\n"
    "    input  wire         clk     , // TOP -> u_ala\n"
    "    input  wire         rstn    , // TOP -> u_ala\n"
    "    input  wire [7:0]   MS_ctrl , // ASIC only\n"
    "\n"
    "    input  wire [31:0]  paddr   // TOP -> u_demux\n"
    ");\n"
    "\n"
    "  sub_ala u_ala (\n"
    "    .clk    (clk    ), // TOP -> u_ala\n"
    "    .rstn   (rstn   ), // TOP -> u_ala\n"
    "    .dbg_out(       ), // u_ala -> NC\n"
    "  );\n"
    "\n"
    "endmodule\n";

inline const char* kTopV2 =
    "module top_wrap (\n"
    "    input  wire         clk     , // TOP -> u_ala\n"
    "    input  wire         rstn    , // TOP -> u_ala, u_a1b\n"
    "`ifndef USE_FPGA\n"
    "    input  wire [7:0]   MS_ctrl , // ASIC only\n"
    "`endif\n"
    "    input  wire [31:0]  paddr   // TOP -> u_demux\n"
    ");\n"
    "\n"
    "  sub_ala u_ala (\n"
    "    .clk    (clk    ), // TOP -> u_ala\n"
    "    .rstn   (rstn1  ), // TOP -> u_ala\n"
    "    .dbg_out(\"NC\"   ), // u_ala -> NC\n"
    "  );\n"
    "\n"
    "endmodule\n";

inline const char* kHoverDemo =
    "`define USE_FPGA 1\n"
    "\n"
    "module sub_ala (\n"
    "    input  clk,\n"
    "    input  rstn,\n"
    "    input  wire [7:0] dbg_bus\n"
    ");\n"
    "endmodule\n"
    "\n"
    "module hover_demo (\n"
    "    input  wire clk,\n"
    "    input  wire rstn1\n"
    ");\n"
    "    localparam DATA_W = 32;\n"
    "    localparam DEPTH  = DATA_W * 2;\n"
    "    localparam AW     = $clog2(DEPTH);\n"
    "\n"
    "    wire [31:12]      addr;\n"
    "    reg  [DATA_W-1:0] data_q;\n"
    "    reg  [AW-1:0]     idx_q;\n"
    "    assign cfg     = 16'h1F40;\n"
    "    assign byte_q  = 8'b1010_0101;\n"
    "    assign data_q  = 32'd8000;\n"
    "\n"
    "    sub_ala u_ala (\n"
    "        .clk    (clk),\n"
    "        .rstn   (rstn1),\n"
    "        .dbg_bus(dbg_bus)\n"
    "    );\n"
    "endmodule\n";

}  // namespace smokev12
